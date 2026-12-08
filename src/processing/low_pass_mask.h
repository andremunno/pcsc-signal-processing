/// @file
/// @brief LowPassMask: ideal low-pass gain

#ifndef PCSC_PROJECT_PROCESSING_LOW_PASS_MASK_H_
#define PCSC_PROJECT_PROCESSING_LOW_PASS_MASK_H_
#include <concepts>
#include <stdexcept>
#include <string>

#include "processing/mask.h"

namespace signal_processing {

/// @brief Ideal low-pass gain: keeps the frequencies up to the cutoff
///
/// @f[
///   G(f) = \begin{cases} 1 & \text{if } f \le f_c \\ 0 & \text{otherwise}
///   \end{cases}
/// @f]
/// The sharp step at @f$ f_c @f$ causes ringing (Gibbs phenomenon) near
/// sharp edges of the filtered signal.
///
/// @tparam T Sample type (float or double)
template <std::floating_point T>
class LowPassMask final : public Mask<T> {
 public:
  /// @brief Creates a low-pass gain
  /// @param cutoff Cutoff frequency @f$ f_c @f$, in cycles per sample (the
  /// highest useful value is 0.5 per axis)
  /// @throws std::invalid_argument If @p cutoff is not positive
  explicit LowPassMask(T cutoff) : cutoff_(cutoff) {
    if (cutoff <= 0) {
      throw std::invalid_argument("cutoff must be greater than 0, got " +
                                  std::to_string(cutoff));
    }
  }

  /// @brief 1 at or below the cutoff, 0 above
  /// @param frequency Radial frequency, in cycles per sample
  /// @return 1 or 0
  T Gain(T frequency) const override {
    if (frequency <= cutoff_) {
      return T{1};
    } else {
      return T{0};
    }
  }

 private:
  T cutoff_;  ///< Cutoff frequency, in cycles per sample
};

}  // namespace signal_processing

#endif  // PCSC_PROJECT_PROCESSING_LOW_PASS_MASK_H_
