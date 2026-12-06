/// @file
/// @brief Text labels describing a plot

#ifndef PCSC_PROJECT_ANALYSIS_PLOT_LABELS_H_
#define PCSC_PROJECT_ANALYSIS_PLOT_LABELS_H_

#include <string>

namespace signal_processing {
/// @brief Title and axis names of a plot
///
/// Filled by the Analysis that produces the data, read by the Output that draws
/// it. Created with a designated initializer, e.g.
/// @code
/// Plot_Labels labels{.title = "Intensity histogram",
/// .x_label = "Intensity",
/// .y_label = "Probability"}
/// @endcode
struct PlotLabels {
  std::string title;    ///< Title shown above the plot
  std::string x_label;  ///< Name of the horizontal axis
  std::string y_label;  ///< Name of the vertical axis
};
}  // namespace signal_processing
#endif  // PCSC_PROJECT_ANALYSIS_PLOT_LABELS_H_
