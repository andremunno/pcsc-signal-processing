//
// Created by Andrea Munno on 02/12/2026.
//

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
template <std::floating_point T, std::size_t N>
class FourierFilter final : public Filter<T, N> {
 public:
  explicit FourierFilter(std::unique_ptr<Mask<T>> mask)
      : mask_(std::move(mask)) {
    if (mask_ == nullptr) {
      throw std::invalid_argument("FourierFilter: mask must not be null");
    }
  }

  void FilterSpectrum(Spectrum<T, N>& spectrum) const {
    Data<T, N> weights = spectrum.RadialFrequencies();
    std::transform(weights.begin(), weights.end(), weights.begin(),
                   [this](T frequency) { return mask_->Gain(frequency); });
    spectrum.Scale(weights);
  }

 protected:
  void ApplyToChannel(Data<T, N>& channel) const override {
    Spectrum<T, N> spectrum = ToSpectrum(channel);
    FilterSpectrum(spectrum);
    channel = FromSpectrum(std::move(spectrum));
  }

 private:
  std::unique_ptr<Mask<T>> mask_;
};
}  // namespace signal_processing

#endif  // PCSC_PROJECT_PROCESSING_FOURIER_FILTER_H_
