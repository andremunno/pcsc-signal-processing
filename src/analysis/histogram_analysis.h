//
// Created by Georges on 12/3/2026.
//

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
#include "data/plot_labels.h"
#include "data/series.h"

namespace signal_processing {
template <std::floating_point T>
class HistogramAnalysis : public Analysis<T> {
 public:
  explicit HistogramAnalysis(std::size_t num_bins,
                             PlotLabels labels = {.title = "Intensity Histogram",
                                                  .x_label = "Intensity",
                                                  .y_label = "Probability"})
      : num_bins_(num_bins), labels_(std::move(labels)) {
    if (num_bins_ == 0) {
      throw std::invalid_argument("Number of bins must be greater than 0");
    }
  }

  Series Compute(std::span<const T> values) const override {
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

    return Series(std::move(x), std::move(y), labels_);
  }

 private:
  std::size_t num_bins_;
  PlotLabels labels_;
};
}  // namespace signal_processing

#endif  // PCSC_PROJECT_ANALYSIS_HISTOGRAM_ANALYSIS_H_
