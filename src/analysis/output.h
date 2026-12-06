/// @file
/// @brief Output: interface for anything that displays Plots.

#ifndef PCSC_PROJECT_ANALYSIS_OUTPUT_H_
#define PCSC_PROJECT_ANALYSIS_OUTPUT_H_

#include <span>

#include "analysis/plot.h"

namespace signal_processing {
/// @brief Interface of every output: displays Plots without owning them
///
/// Defines no display itself. The Pipeline holds a std::unique_ptr<Output> and
/// calls Show() without knowing which output it is (GnuplotOutput, or a future
/// one such as a CSV writer). New outputs are added by deriving this class,
/// without changing the analyses or the Pipeline
class Output {
 public:
  /// @brief Virtual destructor, so that a derived output is destroyed correctly
  /// through a pointer to Output.
  virtual ~Output() = default;

  /// @brief Displays a list of plots in one figure, one subfigure per plot
  /// @param plots Subfigures to display. It is read only, never stored
  /// and several outputs can show the same plots.
  virtual void Show(std::span<const Plot> plots) const = 0;
};
}  // namespace signal_processing

#endif  // PCSC_PROJECT_ANALYSIS_OUTPUT_H_
