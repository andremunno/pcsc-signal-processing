/// @file
/// @brief

#ifndef PCSC_PROJECT_PROCESSING_MASK_H_
#define PCSC_PROJECT_PROCESSING_MASK_H_
#include <concepts>

namespace signal_processing {
template <std::floating_point T>
class Mask {
 public:
  virtual ~Mask() = default;
  virtual T Gain(T frequency) const = 0;
};

}  // namespace signal_processing

#endif  // PCSC_PROJECT_PROCESSING_MASK_H_
