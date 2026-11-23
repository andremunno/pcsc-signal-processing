//
// Created by Georges on 11/23/2026.
//

#ifndef PCSC_PROJECT_SOUND_H
#define PCSC_PROJECT_SOUND_H

#include <utility>
#include <vector>

#include "signal.h"

namespace signal_processing {
class sound : public signal<1> {
 public:
  explicit sound(std::vector<data<double, 1>> channels, const int sample_rate)
      : signal<1>(std::move(channels)), sample_rate_(sample_rate) {}
  [[nodiscard]] int sample_rate() const { return sample_rate_; }

 private:
  int sample_rate_;
};
}  // namespace signal_processing

#endif  // PCSC_PROJECT_SOUND_H
