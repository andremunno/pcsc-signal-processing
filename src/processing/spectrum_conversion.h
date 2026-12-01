//
// Created by Andrea Munno on 02/12/2026.
//

#ifndef PCSC_PROJECT_PROCESSING_SPECTRUM_CONVERSION_H_
#define PCSC_PROJECT_PROCESSING_SPECTRUM_CONVERSION_H_
#include <algorithm>
#include <complex>
#include <concepts>
#include <cstddef>
#include <utility>

#include "../data/data.h"
#include "data/spectrum.h"
#include "processing/fft.h"
namespace signal_processing {

namespace internal {
template <std::floating_point T>
T RealPart(const std::complex<T>& value) {
  return value.real();
}
}  // namespace internal

template <std::floating_point T, std::size_t N>
Spectrum<T, N> ToSpectrum(const Data<T, N>& signal) {
  Data<std::complex<T>, N> coefficients(signal.shape());
  std::copy(signal.begin(), signal.end(), coefficients.begin());
  fft::Forward(coefficients);
  return Spectrum<T, N>(std::move(coefficients));
}

template <std::floating_point T, std::size_t N>
Data<T, N> FromSpectrum(Spectrum<T, N> spectrum) {
  Data<std::complex<T>, N> coefficients = spectrum.TakeData();
  fft::Inverse(coefficients);
  Data<T, N> signal(coefficients.shape());
  std::transform(coefficients.begin(), coefficients.end(), signal.begin(),
                 internal::RealPart<T>);
  return signal;
}

}  // namespace signal_processing
#endif  // PCSC_PROJECT_PROCESSING_SPECTRUM_CONVERSION_H_
