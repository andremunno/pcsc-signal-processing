/// @file
/// @brief Plot : one panel of a figure (labels, drawing style and curves)

#ifndef PCSC_PROJECT_ANALYSIS_PLOT_H_
#define PCSC_PROJECT_ANALYSIS_PLOT_H_

#include <vector>

#include "analysis/plot_labels.h"
#include "analysis/series.h"

namespace signal_processing {

/// @brief How the curves of a Plot are drawn
enum class PlotStyle {  // you either do a plot with boxes or a plot with lines
  kBoxes,               ///< Vertical bars, one per point (ex: Histogram)
  kLines,               ///< Points joined by straight lines (ex: contours)
};

/// @brief One panel of a figure: its labels, its drawing style and its curves.
///
/// Produced by an Analysis (one Plot per channel) and drawn by an Output (one
/// panel per Plot). Created with a designated initializer, ex:
/// @code
/// Plot plot{.labels = {.title = "Intensity histogram",
///                      .x_label = :Intensity",
///                      .y_label = "Probability"},
///           .style = PlotStyle::kBoxes,
///           .series = {Series(std::move(x), std::move(y))}};
/// @endcode
struct Plot {
  PlotLabels labels;                    ///< Title and axis names of the panel
  PlotStyle style = PlotStyle::kBoxes;  ///< How every curve is drawn (with
                                        ///< default being boxes)
  std::vector<Series> series; ///< One curve (histogram) of many
};
}  // namespace signal_processing

#endif  // PCSC_PROJECT_ANALYSIS_PLOT_H_
