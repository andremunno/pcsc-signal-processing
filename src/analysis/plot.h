/// @file
/// @brief Plot: one panel of a figure (labels, drawing style, curves and an
/// optional background image)

#ifndef PCSC_PROJECT_ANALYSIS_PLOT_H_
#define PCSC_PROJECT_ANALYSIS_PLOT_H_

#include <optional>
#include <vector>

#include "analysis/plot_labels.h"
#include "analysis/series.h"
#include "data/data.h"

namespace signal_processing {

/// @brief How the curves of a Plot are drawn
enum class PlotStyle {
  kBoxes,  ///< Vertical bars, one per point (e.g. a histogram)
  kLines,  ///< Points joined by straight lines (e.g. contours)
};

/// @brief One panel of a figure: its labels, its drawing style, its curves and
/// an optional image drawn under them
///
/// Produced by an Analysis (one Plot per channel) and drawn by an Output (one
/// panel per Plot). It is a plain struct, created with a designated
/// initializer, e.g.
/// @code
/// Plot plot{.labels = {.title = "Intensity histogram",
///                      .x_label = "Intensity",
///                      .y_label = "Probability"},
///           .style = PlotStyle::kBoxes,
///           .series = {Series(std::move(x), std::move(y))}};
/// @endcode
/// The Plot owns all its data (copies, not views), so it stays valid after the
/// signal it comes from has been modified or destroyed.
struct Plot {
  PlotLabels labels;                    ///< Title and axis names of the panel
  PlotStyle style = PlotStyle::kBoxes;  ///< How every curve is drawn
  /// Curves of the panel: one (e.g. a histogram) or many (e.g. contours)
  std::vector<Series> series;
  /// Image drawn under the curves (e.g. a copy of the analysed channel, for
  /// contours); empty means no background
  std::optional<Data<double, 2>> background = std::nullopt;
};
}  // namespace signal_processing

#endif  // PCSC_PROJECT_ANALYSIS_PLOT_H_
