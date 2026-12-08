/// @file
/// @brief HighPassMask: ideal high-pass gain

#ifndef PCSC_PROJECT_PROCESSING_HIGH_PASS_MASK_H_
#define PCSC_PROJECT_PROCESSING_HIGH_PASS_MASK_H_
#include <concepts>
#include <stdexcept>
#include <string>

#include "processing/mask.h"

namespace signal_processing {

/// @brief Ideal high-pass gain: keeps the frequencies from the cutoff up
///
/// @f[
///   G(f) = \begin{cases} 1 & \text{if } f \ge f_c \\ 0 & \text{otherwise}
///   \end{cases}
/// @f]
/// It removes the mean value (@f$ f = 0 @f$) and slow variations, and keeps
/// edges and fine details.
///
/// @tparam T Sample type (float or double)
template <std::floating_point T>
class HighPassMask final : public Mask<T> {
 public:
  /// @brief Creates a high-pass gain
  /// @param cutoff Cutoff frequency @f$ f_c @f$, in cycles per sample
  /// @throws std::invalid_argument If @p cutoff is not positive
  explicit HighPassMask(T cutoff) : cutoff_(cutoff) {
    if (cutoff <= 0) {
      throw std::invalid_argument("cutoff must be greater than 0, got " +
                                  std::to_string(cutoff));
    }
  }

  /// @brief 0 below the cutoff, 1 at or above
  /// @param frequency Radial frequency, in cycles per sample
  /// @return 0 or 1
  T Gain(T frequency) const override {
    if (frequency >= cutoff_) {
      return T{1};
    } else {
      return T{0};
    }
  }

 private:
  T cutoff_;  ///< Cutoff frequency, in cycles per sample
};

}  // namespace signal_processing

#endif  // PCSC_PROJECT_PROCESSING_HIGH_PASS_MASK_H_
