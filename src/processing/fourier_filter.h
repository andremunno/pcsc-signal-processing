/// @file
/// @brief FourierFilter: filter that multiplies the spectrum by a gain

#ifndef PCSC_PROJECT_PROCESSING_FOURIER_FILTER_H_
#define PCSC_PROJECT_PROCESSING_FOURIER_FILTER_H_

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <memory>
#include <stdexcept>
#include <utility>

#include "data/data.h"
#include "data/spectrum.h"
#include "processing/filter.h"
#include "processing/mask.h"
#include "processing/spectrum_conversion.h"

namespace signal_processing {

/// @brief Filter acting in the frequency domain
///
/// Each channel is transformed into its spectrum, every coefficient
/// @f$ X_k @f$ is multiplied by the gain of its radial frequency
/// @f$ |f_k| @f$, and the result is transformed back:
/// @f[
///   y = \mathcal{F}^{-1}\big[\, G(|f_k|) \, X_k \,\big].
/// @f]
/// The gain @f$ G @f$ is real and depends only on @f$ |f| @f$, so the phase
/// of every coefficient and the symmetry of the spectrum of a real signal are
/// kept: the filtered signal is real again.
///
/// Strategy: the gain is given by a Mask, so the same class makes a low-pass
/// or a high-pass filter depending on the mask it owns.
///
/// @tparam T Sample type (float or double)
/// @tparam N Number of dimensions of a channel
template <std::floating_point T, std::size_t N>
class FourierFilter final : public Filter<T, N> {
 public:
  /// @brief Creates a filter that owns @p mask
  /// @param mask Gain as a function of the frequency (ownership is moved in)
  /// @throws std::invalid_argument If @p mask is null
  explicit FourierFilter(std::unique_ptr<Mask<T>> mask)
      : mask_(std::move(mask)) {
    if (mask_ == nullptr) {
      throw std::invalid_argument("FourierFilter: mask must not be null");
    }
  }

  /// @brief Multiplies every coefficient of @p spectrum by its gain
  ///
  /// The radial frequencies are replaced, in the same buffer, by their gains
  /// (no second array), then the spectrum is scaled.
  /// @param spectrum Spectrum to modify, in place
  void FilterSpectrum(Spectrum<T, N>& spectrum) const {
    Data<T, N> weights = spectrum.RadialFrequencies();
    std::transform(weights.begin(), weights.end(), weights.begin(),
                   [this](T frequency) { return mask_->Gain(frequency); });
    spectrum.Scale(weights);
  }

 protected:
  /// @brief Filters one channel: spectrum, gains, inverse transform
  ///
  /// While the spectrum exists, the channel takes twice its memory again
  /// (complex coefficients).
  /// @param channel Channel to modify, in place
  void ApplyToChannel(Data<T, N>& channel) const override {
    Spectrum<T, N> spectrum = ToSpectrum(channel);
    FilterSpectrum(spectrum);
    channel = FromSpectrum(std::move(spectrum));
  }

 private:
  std::unique_ptr<Mask<T>> mask_;  ///< Gain as a function of the frequency
};
}  // namespace signal_processing

#endif  // PCSC_PROJECT_PROCESSING_FOURIER_FILTER_H_
