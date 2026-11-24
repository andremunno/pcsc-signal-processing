//
// Created by Georges on 11/23/2026.
//

#ifndef PCSC_PROJECT_SOUND_H
#define PCSC_PROJECT_SOUND_H

#include <utility>
#include <vector>

#include "data/signal.h"

namespace signal_processing {
class Sound : public Signal<1> {
 public:
  explicit Sound(std::vector<Data<double, 1>> channels, const int sample_rate)
      : Signal<1>(std::move(channels)), sample_rate_(sample_rate) {}
  int sample_rate() const { return sample_rate_; }

 private:
  int sample_rate_;
};

}  // namespace signal_processing

#endif  // PCSC_PROJECT_SOUND_H
