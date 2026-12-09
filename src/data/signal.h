/// @file
/// @brief Signal: a set of channels of the same shape.

#ifndef PCSC_PROJECT_DATA_SIGNAL_H_
#define PCSC_PROJECT_DATA_SIGNAL_H_
#include <algorithm>
#include <cassert>
#include <concepts>
#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

#include "data/data.h"

namespace signal_processing {
/// @brief One or more channels of the same shape, describing one signal.
///
/// Base of Image (N = 2) and Sound (N = 1). Each channel is a Data. filters and
/// analyses work on one channel at a time. We need to have at least one
/// channel, all with the same shape.
///
/// @tparam T Sample type (float, double)
/// @tparam N Number of dimensions of each channel *must be greater than 0)
template <std::floating_point T, std::size_t N>
class Signal {
  static_assert(N > 0, "N must be greater than 0");

 public:
  /// Number of dimensions of each channel, readable from the type (ex:
  /// S::kDimension)
  static constexpr std::size_t kDimension = N;

  ///  Sample type of the channels, readable from the type (ex: typename
  ///  S::SampleType)
  using SampleType = T;

  /// @brief Creates a signal from its channels
  /// @param channels Channels of the signal (moved in)
  /// @throws std::invalid_argument If @p channels is empty or the channels have
  /// different shapes
  explicit Signal(std::vector<Data<T, N>> channels)
      : channels_(std::move(channels)) {
    if (channels_.empty()) {
      throw std::invalid_argument("Signal needs at least one channel");
    }
    if (!std::ranges::all_of(channels_, [this](const Data<T, N>& current) {
          return current.shape() == channels_[0].shape();
        })) {
      throw std::invalid_argument("Channels don't have the same shape");
    }
  }

  /// @brief Access one channel
  /// @param i Channel number, smaller than num_channels() (checked by assert)
  /// @return Modifiable reference to the channel @p i
  Data<T, N>& channel(std::size_t i) {
    assert(i < num_channels());
    return channels_[i];
  }

  /// @brief Access one channel
  /// @param i Channel number, smaller than num_channels() (checked by assert)
  /// @return Read only reference to the channel @p i
  const Data<T, N>& channel(std::size_t i) const {
    assert(i < num_channels());
    return channels_[i];
  }

  /// @brief Number of channels of the signal
  /// @return Number of channels (at least one)
  std::size_t num_channels() const { return channels_.size(); }

 private:
  std::vector<Data<T, N>> channels_;  ///< The channels, all with the same shape
};

}  // namespace signal_processing

#endif  // PCSC_PROJECT_DATA_SIGNAL_H_
