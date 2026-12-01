//
// Created by Georges on 11/23/2026.
//

#ifndef PCSC_PROJECT_DATA_SIGNAL_H_
#define PCSC_PROJECT_DATA_SIGNAL_H_
#include <cassert>
#include <concepts>
#include <cstddef>
#include <utility>
#include <vector>
#include <stdexcept>

#include "data/data.h"

namespace signal_processing {
template <std::floating_point T, std::size_t N>
class Signal {
  static_assert(N > 0, "N must be greater than 0");

 public:
  static constexpr std::size_t kDimension = N;
  using SampleType = T;

  explicit Signal(std::vector<Data<T, N>> channels) : channels_(std::move(channels)) {
    if (channels_.empty()) {
      throw std::invalid_argument("Signal needs at least one channel");
    }
    for (const Data<T, N> &current : channels_) {
      if (current.shape() != channels_[0].shape()) {
        throw std::invalid_argument("Channels don't have the same shape");
      }
    }
  }

  Data<T, N> &channel(std::size_t i) {
    assert(i < num_channels());
    return channels_[i];
  }

  const Data<T, N> &channel(std::size_t i) const {
    assert(i < num_channels());
    return channels_[i];
  }

  std::size_t num_channels() const { return channels_.size(); }

 private:
  std::vector<Data<T, N>> channels_;
};

}  // namespace signal_processing

#endif  // PCSC_PROJECT_DATA_SIGNAL_H_
