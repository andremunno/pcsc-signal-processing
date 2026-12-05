/// @file
/// @brief Sound: a one dimensional signal with a sample rate

#ifndef PCSC_PROJECT_DATA_SOUND_H_
#define PCSC_PROJECT_DATA_SOUND_H_

#include <concepts>
#include <stdexcept>
#include <utility>
#include <vector>

#include "data/signal.h"

namespace signal_processing {
/// @brief One dimensional signal holding one or more audio channels.
///
/// Each channel is a Data of shape {number of samples}. Mono sound has one
/// channel, stereo has two. Samples are normalised to [-1,1] by the readers.
///
/// @tparam T Sample type (float or double), with double as a default
template <std::floating_point T = double>
class Sound : public Signal<T, 1> {
 public:
  /// @brief Creates a sound from its channels and sample rate.
  /// @param channels Channels of the sound, all with the same number of
  /// samples, taken over by the sound (with std::move)
  /// @param sample_rate Number of samples per second, in Hz
  /// @throws std::invalid_argument If @p channels is empty or the channels have
  /// different lengths (checked by Signal), or if @p sample_rate is not
  /// positive.
  explicit Sound(std::vector<Data<T, 1>> channels, int sample_rate)
      : Signal<T, 1>(std::move(channels)), sample_rate_(sample_rate) {
    if (sample_rate_ <= 0) {
      throw std::invalid_argument("Sample rate must be greater than 0");
    }
  }

  /// @brief Returns the sample rate
  /// @return Number of samples per second, in Hz
  int sample_rate() const { return sample_rate_; }

 private:
  int sample_rate_;  ///< Samples per second, in Hz. Always positive.
};

}  // namespace signal_processing

#endif  // PCSC_PROJECT_DATA_SOUND_H_
