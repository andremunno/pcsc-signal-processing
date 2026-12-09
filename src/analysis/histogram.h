/// @file
/// @brief Histogram: values counted in equal width bins. Shared by
/// HistogramAnalysis (which plots it) and Otsu's method in ContourAnalysis
/// (which searches it for the best level).

#ifndef PCSC_PROJECT_ANALYSIS_HISTOGRAM_H_
#define PCSC_PROJECT_ANALYSIS_HISTOGRAM_H_

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <span>
#include <stdexcept>
#include <vector>

namespace signal_processing {

/// @brief Values counted in equal width bins, from the smallest to the largest
/// value
struct Histogram {
  double lowest = 0.0;  ///< Start of the first bin (the smallest value)
  double width = 0.0;   ///< Width of every bin; 0 if all the values are equal
  std::vector<std::size_t> counts;  ///< Number of values in each bin

  /// @brief Center of one bin
  /// @param k Index of the bin
  /// @return lowest + (k + 1/2) * width
  double BinCenter(std::size_t k) const {
    return lowest + (static_cast<double>(k) + 0.5) * width;
  }
};

/// @brief Counts values in equal width bins
///
/// The bins cover [smallest value, largest value]; the largest value is
/// counted in the last bin. If all the values are equal, the width is 0 and
/// every value is counted in the first bin.
/// @tparam T Type of the values (float or double)
/// @param values Values to count (read only and not copied)
/// @param num_bins Number of bins
/// @return The histogram, with num_bins counts summing to values.size()
/// @throws std::invalid_argument If @p values is empty or @p num_bins is 0
template <std::floating_point T>
Histogram ComputeHistogram(std::span<const T> values, std::size_t num_bins) {
  if (values.empty()) {
    throw std::invalid_argument("Cannot compute a histogram of no values");
  }
  if (num_bins == 0) {
    throw std::invalid_argument("A histogram needs at least one bin");
  }
  const auto [min_it, max_it] =
      std::minmax_element(values.begin(), values.end());
  Histogram histogram;
  histogram.lowest = *min_it;
  histogram.width = (static_cast<double>(*max_it) - histogram.lowest) /
                    static_cast<double>(num_bins);
  histogram.counts.assign(num_bins, 0);
  for (const T value : values) {
    std::size_t bin = 0;
    if (histogram.width > 0.0) {
      // The largest value gives num_bins: it is put in the last bin
      bin = std::min(static_cast<std::size_t>((value - histogram.lowest) /
                                              histogram.width),
                     num_bins - 1);
    }
    ++histogram.counts[bin];
  }
  return histogram;
}

}  // namespace signal_processing

#endif  // PCSC_PROJECT_ANALYSIS_HISTOGRAM_H_
