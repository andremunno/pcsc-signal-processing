//
// Created by Andrea Munno on 03/12/2026.
//

#include "analysis/gnuplot_output.h"

#include <algorithm>
#include <filesystem>
#include <stdexcept>
#include <utility>
#include <vector>

#include "gnuplot-iostream.h"

namespace signal_processing {

GnuplotOutput::GnuplotOutput(std::filesystem::path output_file)
    : output_file_(std::move(output_file)) {}

void GnuplotOutput::Show(const Series& series) const {
  Gnuplot gp;
  if (!output_file_.empty()) {
    const std::filesystem::path directory = output_file_.parent_path();
    if (!directory.empty() && !std::filesystem::exists(directory)) {
      throw std::runtime_error("GnuplotOutput: directory does not exist: " +
                               directory.string());
    }
    gp << "set terminal pngcairo\n";
    gp << "set output '" << output_file_.string() << "'\n";
  }
  gp << "set title '" << series.label().title << "'\n";
  gp << "set xlabel '" << series.label().x_label << "'\n";
  gp << "set ylabel '" << series.label().y_label << "'\n";
  gp << "set style fill solid\n";
  gp << "plot '-' with boxes title ''\n";

  std::vector<std::pair<double, double>> points(series.x_values().size());
  std::transform(series.x_values().begin(), series.x_values().end(),
                 series.y_values().begin(), points.begin(),
                 [](double x, double y) { return std::pair{x, y}; });

  gp.send1d(points);
}
}  // namespace signal_processing