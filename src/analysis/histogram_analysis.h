/// @file
/// @brief HistogramAnalysis: probability distribution of the values of each
/// channel

#ifndef PCSC_PROJECT_ANALYSIS_HISTOGRAM_ANALYSIS_H_
#define PCSC_PROJECT_ANALYSIS_HISTOGRAM_ANALYSIS_H_

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

#include "analysis/analysis.h"
#include "analysis/plot.h"

namespace signal_processing {
/// @brief Splits the range of a channel's values into equal bins and gives the
/// fraction of values that falls into each bin
///
/// The bins span the smallest to the largest value of the channel, so values in
/// any range work. Gives the discrete probability density of the pixel
/// intensities (or audio samples). The shape of the channel is not used, so the
/// same class works for images and sounds.
///
/// @tparam T Sample type of the analysed values (float or double).
/// @tparam N Number of dimensions of each channel (2 for images, 1 for sound).
template <std::floating_point T, std::size_t N>
class HistogramAnalysis : public Analysis<T, N> {
 public:
  /// @brief Creates a histogram analysis.
  /// @param num_bins Number of equal width bins (from the configuration file)
  /// @param labels Title and axis names of every resulting plot. It defaults to
  /// "Intensity Histogram", "Intensity", "Probability".
  /// @throws std::invalid_argument If @p num_bins is 0
  explicit HistogramAnalysis(
      std::size_t num_bins, PlotLabels labels = {.title = "Intensity Histogram",
                                                 .x_label = "Intensity",
                                                 .y_label = "Probability"})
      : num_bins_(num_bins), labels_(std::move(labels)) {
    if (num_bins_ == 0) {
      throw std::invalid_argument("Number of bins must be greater than 0");
    }
  }

 protected:
  /// @brief Computes the histogram of one channel
  ///
  /// If all values are equal, the range is zero: every value is counted in the
  /// first bin, and every x equals that value
  /// @param channel Channel to analyse (read only and not copied)
  /// @return A Plot drawn with boxes, holding one Series (x = center of each
  /// bin, y = fraction of the values in that bin, summing to 1) and the stored
  /// labels
  /// @throws std::invalid_argument If @p channel has no values
  Plot ComputeChannel(const Data<T, N>& channel) const override {
    const std::span<const T> values = channel.values();
    if (values.empty()) {
      throw std::invalid_argument(
          "HistogramAnalysis: cannot compute a histogram of no values");
    }
    const auto [min_it, max_it] =
        std::minmax_element(values.begin(), values.end());
    const double lowest = *min_it;
    const double highest = *max_it;
    const double width = (highest - lowest) / num_bins_;

    std::vector<std::size_t> counts(num_bins_, 0);
    for (const T value : values) {
      std::size_t bin = 0;
      if (width > 0.0) {
        bin = std::min(static_cast<std::size_t>((value - lowest) / width),
                       num_bins_ - 1);
      }
      ++counts[bin];
    }

    std::vector<double> x(num_bins_);
    for (std::size_t k = 0; k < num_bins_; ++k) {
      x[k] = lowest + (static_cast<double>(k) + 0.5) * width;
    }

    const auto total = static_cast<double>(values.size());
    std::vector<double> y(num_bins_);
    std::transform(counts.begin(), counts.end(), y.begin(),
                   [total](std::size_t count) {
                     return static_cast<double>(count) / total;
                   });

    std::vector<Series> series;
    series.emplace_back(std::move(x), std::move(y));
    return Plot{.labels = labels_,
                .style = PlotStyle::kBoxes,
                .series = std::move(series)};
  }

 private:
  std::size_t num_bins_;  ///< Number of bins, always at least 1
  PlotLabels labels_;     ///< Labels copied into every Plot returned
};
}  // namespace signal_processing

#endif  // PCSC_PROJECT_ANALYSIS_HISTOGRAM_ANALYSIS_H_
