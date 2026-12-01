//
// Created by Georges on 11/23/2026.
//

#ifndef PCSC_PROJECT_DATA_SOUND_H_
#define PCSC_PROJECT_DATA_SOUND_H_

#include <concepts>
#include <utility>
#include <vector>
#include <stdexcept>

#include "data/signal.h"

namespace signal_processing {
template <std::floating_point T = double>
class Sound : public Signal<T, 1> {
 public:
  explicit Sound(std::vector<Data<T, 1>> channels, int sample_rate)
      : Signal<T, 1>(std::move(channels)), sample_rate_(sample_rate) {
    if (sample_rate_ <= 0) {
      throw std::invalid_argument("Sample rate must be greater than 0");
    }
  }
  int sample_rate() const { return sample_rate_; }

 private:
  int sample_rate_;
};

}  // namespace signal_processing

#endif  // PCSC_PROJECT_DATA_SOUND_H_
