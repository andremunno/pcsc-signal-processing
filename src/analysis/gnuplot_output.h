/// @file
/// @brief GnuplotOutput: draws Plots with gnuplot, in a window or a PNG file

#ifndef PCSC_PROJECT_ANALYSIS_GNUPLOT_OUTPUT_H_
#define PCSC_PROJECT_ANALYSIS_GNUPLOT_OUTPUT_H_

#include <filesystem>
#include <span>

#include "analysis/output.h"
#include "analysis/plot.h"

namespace signal_processing {
/// @brief Output that draws Plots with gnuplot (through gnuplot-iostream)
///
/// Each Plot becomes one panel of the figure, stacked vertically (gnuplot
/// multiplot), and all the curves of a Plot are drawn in its panel with the
/// style of the Plot. Requires the gnuplot program to be installed.
class GnuplotOutput final : public Output {
 public:
  /// @brief Creates an output drawing in a window or in a PNG file
  /// @param output_file Path of the PNG file to write; if empty, the figure
  ///        is shown in a window
  explicit GnuplotOutput(std::filesystem::path output_file = {});

  /// @brief Draws the plots, one panel each, in a window or in the PNG file
  /// @param plots Panels to draw
  /// @throws std::invalid_argument If @p plots is empty
  /// @throws std::runtime_error If the directory of the PNG file does not
  ///         exist, or if the PNG file was not written (ex: gnuplot is not
  ///         installed)
  void Show(std::span<const Plot> plots) const override;

 private:
  std::filesystem::path output_file_;  ///< PNG file, or empty for a window
};

}  // namespace signal_processing

#endif  // PCSC_PROJECT_ANALYSIS_GNUPLOT_OUTPUT_H_
