/// @file
/// @brief Analysis: interface for anything that turns values into a plottable
/// result

#ifndef PCSC_PROJECT_ANALYSIS_ANALYSIS_H_
#define PCSC_PROJECT_ANALYSIS_ANALYSIS_H_

#include <concepts>
#include <span>

#include "data/series.h"

namespace signal_processing {
/// @brief Interface of every analysis: values in, Series out.
///
/// Defines no computation itself. The Pipeline holds a
/// std::unique_ptr<Analysis<T>> and calls Compute() without knowing which
/// analysis it is, so new analysis are added by deriving from this class,
/// without changing the Pipeline.
///
/// @tparam T Sample type of the analysed values (float or double)
template <std::floating_point T>
class Analysis {
 public:
  /// @brief Virtual destructor, so that a derived analysis is destroyed
  /// correctly through a pointer to Analysis
  virtual ~Analysis() = default;

  /// @brief Analyses a list of values
  /// @tparam values Values to analyse (ex: the pixels of one channel) (read
  /// only, and not copied)
  /// @return The result as x/y points with labels, ready to be displayed by an
  /// Output.
  virtual Series Compute(std::span<const T> values) const = 0;
};
}  // namespace signal_processing

#endif  // PCSC_PROJECT_ANALYSIS_ANALYSIS_H_
