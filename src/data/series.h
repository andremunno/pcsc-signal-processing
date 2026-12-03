//
// Created by Georges on 12/3/2026.
//

#ifndef PCSC_PROJECT_DATA_SERIES_H_
#define PCSC_PROJECT_DATA_SERIES_H_

#include <cassert>
#include <span>
#include <utility>
#include <vector>

#include "data/plot_labels.h"

namespace signal_processing {
class Series {
 public:
  Series(std::vector<double> x, std::vector<double> y, PlotLabels label)
      : x_values_(std::move(x)),
        y_values_(std::move(y)),
        label_(std::move(label)) {
    assert((x_values_.size() == y_values_.size()) &&
           "x and y must be the same size");
  }

  std::span<const double> x_values() const { return x_values_; }

  std::span<const double> y_values() const { return y_values_; }

  const PlotLabels& label() const { return label_; }

 private:
  std::vector<double> x_values_;
  std::vector<double> y_values_;
  PlotLabels label_;
};
}  // namespace signal_processing

#endif  // PCSC_PROJECT_DATA_SERIES_H_