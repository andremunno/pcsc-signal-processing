//
// Created by Andrea Munno on 03/12/2026.
//

#include "analysis/gnuplot_output.h"

#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

#include "gnuplot-iostream.h"

namespace signal_processing {

namespace {
// Plots one series in the current plot (or subplot of a multiplot)
void PlotSeries(Gnuplot& gp, const Series& series) {
  gp << "set title '" << series.label().title << "'\n";
  gp << "set xlabel '" << series.label().x_label << "'\n";
  gp << "set ylabel '" << series.label().y_label << "'\n";
  gp << "plot '-' with boxes notitle\n";

  std::vector<std::pair<double, double>> points(series.x_values().size());
  std::transform(series.x_values().begin(), series.x_values().end(),
                 series.y_values().begin(), points.begin(),
                 [](double x, double y) { return std::pair{x, y}; });

  gp.send1d(points);
}
}  // namespace

GnuplotOutput::GnuplotOutput(std::filesystem::path output_file)
    : output_file_(std::move(output_file)) {}

void GnuplotOutput::Show(std::span<const Series> series) const {
  if (series.empty()) {
    throw std::invalid_argument(
        "GnuplotOutput: nothing to show, no series given");
  }
  const std::size_t n = series.size();
  Gnuplot gp;
  if (!output_file_.empty()) {
    const std::filesystem::path directory = output_file_.parent_path();
    if (!directory.empty() && !std::filesystem::exists(directory)) {
      throw std::runtime_error("GnuplotOutput: directory does not exist: " +
                               directory.string());
    }
    // The image gets taller with the number of subplots
    gp << "set terminal pngcairo size 800," << 400 * n << "\n";
    gp << "set output '" << output_file_.string() << "'\n";
  }
  gp << "set style fill solid\n";

  // More than one series: one subplot each, stacked vertically
  if (n > 1) {
    gp << "set multiplot layout " << n << ",1\n";
  }
  for (const Series& s : series) {
    PlotSeries(gp, s);
  }
  if (n > 1) {
    gp << "unset multiplot\n";
  }
}
}  // namespace signal_processing
