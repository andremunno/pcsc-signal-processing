//
// Created by Georges on 11/23/2026.
//

#ifndef PCSC_PROJECT_SIGNAL_H
#define PCSC_PROJECT_SIGNAL_H
#include <cassert>
#include <cstddef>
#include <utility>
#include <vector>

#include "data.h"

namespace signal_processing {
template <std::size_t N>
class signal {
  static_assert(N > 0, "N must be greater than 0");

 public:
  static constexpr std::size_t kDimension = N;

  explicit signal(std::vector<data<double, N> > channels)
      : channels_(std::move(channels)) {}

  [[nodiscard]] data<double, N> &channel(std::size_t i) {
    assert(i < num_channels());
    return channels_[i];
  }

  [[nodiscard]] const data<double, N> &channel(std::size_t i) const {
    assert(i < num_channels());
    return channels_[i];
  }

  [[nodiscard]] std::size_t num_channels() const { return channels_.size(); }

 private:
  std::vector<data<double, N> > channels_;
};
}  // namespace signal_processing
#endif  // PCSC_PROJECT_SIGNAL_H
