//
// Created by Georges on 12/3/2026.
//

#ifndef PCSC_PROJECT_ANALYSIS_HISTOGRAM_ANALYSIS_H_
#define PCSC_PROJECT_ANALYSIS_HISTOGRAM_ANALYSIS_H_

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
  explicit HistogramAnalysis(std::size_t num_bins) : num_bins_(num_bins) {
    if (num_bins_ == 0)
      throw std::invalid_argument("Number of bins must be greater than 0");
  }

  Series Compute(std::span<const T> values) const override {
    double h = 1.0 / num_bins_;
    std::vector<std::size_t> counts(num_bins_, 0);
    for (auto m : values) {
      for (std::size_t k = 0; k < num_bins_; k++) {
        double lower = k * h;
        double upper = (k + 1) * h;
        bool is_last = (k == num_bins_ - 1);
        if ((m >= lower) && ((m < upper) || is_last)) {
          counts[k]++;
          break;
        }
      }
    }
    std::size_t total = 0;
    for (auto m : counts) {
      total += m;
    }

    std::vector<double> y(num_bins_, 0);
    std::vector<double> x(num_bins_, 0);
    for (std::size_t k = 0; k < num_bins_; k++) {
      y[k] = static_cast<double>(counts[k]) / total;
      x[k] = (k + 0.5) * h;
    }

    PlotLabels labels = {.title = "Intensity Histogram",
                         .x_label = "Intensity",
                         .y_label = "Probability"};
    return Series(std::move(x), std::move(y), std::move(labels));
  }

 private:
  std::size_t num_bins_;
};
}  // namespace signal_processing

#endif  // PCSC_PROJECT_ANALYSIS_HISTOGRAM_ANALYSIS_H_
