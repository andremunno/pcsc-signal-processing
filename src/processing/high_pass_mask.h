///@file
///@brief

#ifndef PCSC_PROJECT_PROCESSING_HIGH_PASS_MASK_H_
#define PCSC_PROJECT_PROCESSING_HIGH_PASS_MASK_H_
#include <concepts>
#include <stdexcept>
#include <string>

#include "processing/mask.h"

namespace signal_processing {
template <std::floating_point T>
class HighPassMask final : public Mask<T> {
 public:
  explicit HighPassMask(T cutoff) : cutoff_(cutoff) {
    if (cutoff <= 0) {
      throw std::invalid_argument("cutoff must be greater than 0, got " +
                                  std::to_string(cutoff));
    }
  }
  T Gain(T frequency) const override {
    if (frequency >= cutoff_) {
      return T{1};
    } else {
      return T{0};
    }
  }

 private:
  T cutoff_;
};

}  // namespace signal_processing

#endif  // PCSC_PROJECT_PROCESSING_HIGH_PASS_MASK_H_