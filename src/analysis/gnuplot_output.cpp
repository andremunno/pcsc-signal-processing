/// @file
/// @brief Implementation of GnuplotOutput on top of gnuplot-iostream

#include "analysis/gnuplot_output.h"

#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "gnuplot-iostream.h"

#include "analysis/plot.h"
#include "data/data.h"

namespace signal_processing {

namespace {
// Gnuplot name of the drawing style of a Plot
std::string StyleName(PlotStyle style) {
  switch (style) {
    case PlotStyle::kBoxes:
      return "boxes";
    case PlotStyle::kLines:
      return "lines";
  }
  return "lines";
}

// Sends the (x, y) points of one curve to gnuplot
void SendSeries(Gnuplot& gp, const Series& series) {
  std::vector<std::pair<double, double>> points(series.x_values().size());
  std::transform(series.x_values().begin(), series.x_values().end(),
                 series.y_values().begin(), points.begin(),
                 [](double x, double y) { return std::pair{x, y}; });
  gp.send1d(points);
}

// Sends an image to gnuplot as an inline matrix: one line per row, values
// separated by spaces, then "e". With "matrix with image", x is the column
// and y the row of each pixel, as in the coordinates of the curves.
void SendBackground(Gnuplot& gp, const Data<double, 2>& image) {
  const std::size_t rows = image.shape()[0];
  for (std::size_t row = 0; row < rows; ++row) {
    for (const double value : image.Line({row})) {
      gp << value << ' ';
    }
    gp << '\n';
  }
  gp << "e\n";
}

// Draws one Plot in the current panel: labels, axes, then all its curves.
// Gnuplot settings persist from one panel to the next, so every setting that
// depends on the style is set again for each panel.
void PlotPanel(Gnuplot& gp, const Plot& plot) {
  gp << "set title '" << plot.labels.title << "'\n";
  gp << "set xlabel '" << plot.labels.x_label << "'\n";
  gp << "set ylabel '" << plot.labels.y_label << "'\n";
  if (plot.style == PlotStyle::kLines) {
    // Lines are used for shapes (e.g. contours of an image): same scale on
    // both axes, and y pointing down as the rows of an image
    gp << "set size ratio -1\n";
    gp << "set yrange [*:*] reverse\n";
    // Axes end exactly at the data (no extra margin around an image)
    gp << "set autoscale xfix\n";
    gp << "set autoscale yfix\n";
  } else {
    gp << "set size noratio\n";
    // Bars start from 0, so their heights can be compared
    gp << "set yrange [0:*] noreverse\n";
    gp << "set autoscale x\n";
  }

  // An empty panel (no background and no curve, e.g. no contour found):
  // gnuplot needs something to plot, so it draws a constant outside the
  // visible range (only the axes appear)
  if (!plot.background && plot.series.empty()) {
    gp << "plot [0:1][0:1] 2 notitle\n";
    return;
  }

  // One plot command with one '-' item per data block, then the data in the
  // same order: first the background image, if any, then every curve
  std::vector<std::string> items;
  std::string curve = "'-' with " + StyleName(plot.style) + " notitle";
  if (plot.background) {
    // Gray levels for the image, and curves in a color visible on it
    gp << "set palette gray\n";
    gp << "unset colorbox\n";
    items.push_back("'-' matrix with image notitle");
    curve += " lc rgb 'red'";
  }
  items.insert(items.end(), plot.series.size(), curve);

  gp << "plot " << items[0];
  for (std::size_t i = 1; i < items.size(); ++i) {
    gp << ", " << items[i];
  }
  gp << "\n";
  if (plot.background) {
    SendBackground(gp, *plot.background);
  }
  for (const Series& series : plot.series) {
    SendSeries(gp, series);
  }
}
}  // namespace

GnuplotOutput::GnuplotOutput(std::filesystem::path output_file)
    : output_file_(std::move(output_file)) {}

void GnuplotOutput::Show(std::span<const Plot> plots) const {
  if (plots.empty()) {
    throw std::invalid_argument(
        "GnuplotOutput: nothing to show, no plot given");
  }
  const std::size_t n = plots.size();
  if (!output_file_.empty()) {
    const std::filesystem::path directory = output_file_.parent_path();
    if (!directory.empty() && !std::filesystem::exists(directory)) {
      throw std::runtime_error("GnuplotOutput: directory does not exist: " +
                               directory.string());
    }
    // An old file would hide a failure of gnuplot in the check below
    std::filesystem::remove(output_file_);
  }

  {
    Gnuplot gp;
    if (!output_file_.empty()) {
      // The image gets taller with the number of panels
      gp << "set terminal pngcairo size 800," << 400 * n << "\n";
      gp << "set output '" << output_file_.string() << "'\n";
    }
    gp << "set style fill solid\n";

    // More than one plot: one panel each, stacked vertically
    if (n > 1) {
      gp << "set multiplot layout " << n << ",1\n";
    }
    for (const Plot& plot : plots) {
      PlotPanel(gp, plot);
    }
    if (n > 1) {
      gp << "unset multiplot\n";
    }
  }  // gp is destroyed here: it closes the pipe and waits for gnuplot to end

  // gnuplot-iostream does not report a missing gnuplot program, so we check
  // that the file was really written
  if (!output_file_.empty() && !std::filesystem::exists(output_file_)) {
    throw std::runtime_error("GnuplotOutput: could not write \"" +
                             output_file_.string() +
                             "\" (is gnuplot installed?)");
  }
}
}  // namespace signal_processing
