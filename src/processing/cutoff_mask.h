/// @file
/// @brief CutoffMask: common base of the masks defined by one cutoff frequency

#ifndef PCSC_PROJECT_PROCESSING_CUTOFF_MASK_H_
#define PCSC_PROJECT_PROCESSING_CUTOFF_MASK_H_
#include <cmath>
#include <concepts>
#include <stdexcept>
#include <string>

#include "processing/mask.h"

namespace signal_processing {

/// @brief Mask defined by one cutoff frequency @f$ f_c @f$
///
/// Holds and checks the cutoff, which LowPassMask and HighPassMask share; each
/// of them only defines its Gain. Still abstract (Gain is not defined here).
/// Masks with other parameters (a Gaussian width, two cutoffs for a band)
/// derive directly from Mask.
///
/// @tparam T Sample type (float or double)
template <std::floating_point T>
class CutoffMask : public Mask<T> {
 public:
  /// @brief Cutoff frequency
  /// @return @f$ f_c @f$, in cycles per sample
  T cutoff() const { return cutoff_; }

 protected:
  /// @brief Stores the cutoff (only called by the derived masks)
  /// @param cutoff Cutoff frequency @f$ f_c @f$, in cycles per sample (the
  /// highest useful value is 0.5 per axis)
  /// @throws std::invalid_argument If @p cutoff is not a positive finite number
  explicit CutoffMask(T cutoff) : cutoff_(cutoff) {
    // !(cutoff > 0) is also true for NaN, for which every comparison is false
    if (!(cutoff > 0) || !std::isfinite(cutoff)) {
      throw std::invalid_argument("cutoff must be a finite number > 0, got " +
                                  std::to_string(cutoff));
    }
  }

 private:
  T cutoff_;  ///< Cutoff frequency, in cycles per sample
};

}  // namespace signal_processing

#endif  // PCSC_PROJECT_PROCESSING_CUTOFF_MASK_H_
