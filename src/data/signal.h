//
// Created by Georges on 11/23/2026.
//

#ifndef PCSC_PROJECT_SIGNAL_H
#define PCSC_PROJECT_SIGNAL_H
#include <cassert>
#include <cstddef>
#include <utility>
#include <vector>

#include "data/data.h"

namespace signal_processing {
template <std::size_t N>
class Signal {
  static_assert(N > 0, "N must be greater than 0");

 public:
  static constexpr std::size_t kDimension = N;

  explicit Signal(std::vector<Data<double, N> > channels)
      : channels_(std::move(channels)) {}

  Data<double, N> &channel(std::size_t i) {
    assert(i < num_channels());
    return channels_[i];
  }

  const Data<double, N> &channel(std::size_t i) const {
    assert(i < num_channels());
    return channels_[i];
  }

  std::size_t num_channels() const { return channels_.size(); }

 private:
  std::vector<Data<double, N> > channels_;
};

}  // namespace signal_processing

#endif  // PCSC_PROJECT_SIGNAL_H
