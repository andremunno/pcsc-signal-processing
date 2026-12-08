/// @file
/// @brief Conversions between a real channel and its Spectrum

#ifndef PCSC_PROJECT_PROCESSING_SPECTRUM_CONVERSION_H_
#define PCSC_PROJECT_PROCESSING_SPECTRUM_CONVERSION_H_
#include <algorithm>
#include <complex>
#include <concepts>
#include <cstddef>
#include <utility>

#include "data/data.h"
#include "data/spectrum.h"
#include "processing/fft.h"
namespace signal_processing {

/// Helpers of the conversions. Not meant to be used directly.
namespace internal {
/// @brief Real part of a complex number (used with std::transform)
/// @param value Complex number
/// @return Its real part
template <std::floating_point T>
T RealPart(const std::complex<T>& value) {
  return value.real();
}
}  // namespace internal

/// @brief Computes the spectrum of a real channel (forward FFT)
///
/// The real values are copied into a complex array (imaginary parts 0),
/// which is then transformed in place.
/// @param signal Channel to transform (read only, not modified)
/// @return Its Fourier coefficients
template <std::floating_point T, std::size_t N>
Spectrum<T, N> ToSpectrum(const Data<T, N>& signal) {
  Data<std::complex<T>, N> coefficients(signal.shape());
  std::copy(signal.begin(), signal.end(), coefficients.begin());
  fft::Forward(coefficients);
  return Spectrum<T, N>(std::move(coefficients));
}

/// @brief Computes the real channel of a spectrum (inverse FFT)
///
/// Only the real part is kept: when the spectrum has the symmetry of a real
/// signal, @f$ X_{-k} = \overline{X_k} @f$ (kept by every gain that depends
/// only on @f$ |f| @f$), the imaginary parts are zero up to rounding errors.
/// @param spectrum Spectrum taken by value: the caller moves it in, and its
/// coefficients are reused for the inverse transform without a copy
/// @return The channel in the signal domain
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
