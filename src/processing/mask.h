/// @file
/// @brief Mask: gain of a Fourier filter as a function of the frequency

#ifndef PCSC_PROJECT_PROCESSING_MASK_H_
#define PCSC_PROJECT_PROCESSING_MASK_H_
#include <concepts>

namespace signal_processing {

/// @brief Gain of a Fourier filter as a function of the frequency
///
/// The gain @f$ G(f) @f$ (also called frequency response of the filter) says
/// how much of each frequency is kept: 1 keeps it, 0 removes it, a value in
/// between attenuates it. A new kind of Fourier filter only needs a new
/// subclass with its own Gain.
///
/// @tparam T Sample type (float or double)
template <std::floating_point T>
class Mask {
 public:
  virtual ~Mask() = default;

  /// @brief Gain for one frequency
  /// @param frequency Radial frequency, in cycles per sample (non negative)
  /// @return The factor applied to the coefficients of that frequency
  virtual T Gain(T frequency) const = 0;
};

}  // namespace signal_processing

#endif  // PCSC_PROJECT_PROCESSING_MASK_H_
