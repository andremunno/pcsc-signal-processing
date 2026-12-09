/// @file
/// @brief Spectrum: frequency domain representation of one channel

#ifndef PCSC_PROJECT_DATA_SPECTRUM_H_
#define PCSC_PROJECT_DATA_SPECTRUM_H_

#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <complex>
#include <concepts>
#include <cstddef>
#include <utility>

#include "data/data.h"

namespace signal_processing {
/// @brief Fourier coefficients of one channel, with frequency domain helpers.
///
/// Holds the complex output of the FFT for a single channel (it owns a Data of
/// complex values instead of inheriting from Data).
/// Produced by the FFT, modified by Fourier filters, and given back to inverse
/// FFT with TakeData().
///
/// @tparam T Real type of the coefficients (float or double).
/// @tparam N Number of dimensions (1 for sound, 2 for images).
template <std::floating_point T, std::size_t N>
class Spectrum {
 public:
  /// @brief Creates a spectrum from FFT coefficients
  /// @param data Complex coefficients, in the FFT's bin order (moved in)
  explicit Spectrum(Data<std::complex<T>, N> data) : data_(std::move(data)) {}

  /// @brief Computes the magnitude |z| of every coefficient.
  ///
  /// The magnitude is the strength of each frequency in the signal.
  /// @return Real Data of the same shape as the spectrum.
  Data<T, N> Magnitude() const {
    auto abs_lambda = [](std::complex<T> v) { return std::abs(v); };
    return ApplyElementWise(abs_lambda);
  }

  /// @brief Compute the phase of arg(z) of every coefficient.
  ///
  /// The phase is the shift of each frequency;s wave; it carries the position
  /// information of the signal.
  /// @return Real Data of the same shape, values in radians in (-pi, pi].
  Data<T, N> Phase() const {
    auto arg_lambda = [](std::complex<T> v) { return std::arg(v); };
    return ApplyElementWise(arg_lambda);
  }

  /// @brief Returns the frequency of bin @p k along one axis
  ///
  /// Bin k stands for the wave that makes exactly k full oscillations along
  /// the n samples of the axis, so its frequency is
  /// @f[
  ///   f_k = \begin{cases} k/n & k \le n/2 \\ (k - n)/n & k > n/2 \end{cases}
  /// @f]
  /// cycles per sample. For k > n/2 the samples of that wave are the same as
  /// those of a wave with k - n oscillations (backwards), which is the
  /// frequency kept. Example with n = 8: bin 1 is 1/8, bin 4 is 1/2, bin 7 is
  /// -1/8. The frequencies depend only on n, not on the values.
  /// @param axis Axis number, which is smaller than N (checked by assert)
  /// @param k Bin number, smaller than the size of @p axis (checked by assert)
  /// @return Frequency in cycles per sample, in [-1/2, 1/2]
  /// @note For a sound, multiply by the sample rate to get Hz.
  T BinFrequency(std::size_t axis, std::size_t k) const {
    assert(axis < N && "axis out of bounds");
    const auto& shape_vect = data_.shape();
    const std::size_t n = shape_vect[axis];
    assert(k < n && "Number of bins out of bounds");
    if (k <= n / 2) return static_cast<T>(k) / n;
    return (static_cast<T>(k) - static_cast<T>(n)) / n;
  }

  /// @brief Hands the coefficients over to the caller without copying.
  /// @return The complex coefficients (moved out)
  /// @warning The spectrum is left empty afterwards. Do not use it again.
  Data<std::complex<T>, N> TakeData() { return std::move(data_); }

  /// @brief Computes the radial frequency of every bin
  ///
  /// The radial frequency is the distance from frequency zero:
  /// the square root of the sum of the squared per axis frequencies. It lets a
  /// mask treat all directions equally.
  /// @return Real Data of the same shape, values in cycles per sample.
  Data<T, N> RadialFrequencies() const {
    Data<T, N> result(data_.shape());
    for (std::size_t i = 0; i < data_.size(); ++i) {
      std::array<std::size_t, N> index = data_.MultiIndex(i);
      T sum_of_squares = T{0};
      for (std::size_t axis = 0; axis < N; ++axis) {
        const T f = BinFrequency(axis, index[axis]);
        sum_of_squares += f * f;
      }
      result(index) = std::sqrt(sum_of_squares);
    }
    return result;
  }

  /// @brief Multiplies every coefficient by a real gain.
  ///
  /// Used by Fourier filters to keep (gain 1), remove (gain 0), or damping each
  /// frequency
  /// @param gains One gain per bin. It must have the same shape as the spectrum
  /// (checked by assert)
  void Scale(const Data<T, N>& gains) {
    assert(gains.shape() == data_.shape());
    std::transform(data_.begin(), data_.end(), gains.begin(), data_.begin(),
                   [](const std::complex<T>& c, const T g) { return c * g; });
  }

 private:
  /// @brief Applies a function to every coefficient
  /// @tparam F callable taking a std::complex<T> and returning a real value
  /// @param f function applied to each coefficient
  /// @return Real data of the same shape holding f of each coefficient
  template <std::invocable<std::complex<T>> F>
  Data<T, N> ApplyElementWise(F f) const {
    Data<T, N> result(data_.shape());
    std::transform(data_.begin(), data_.end(), result.begin(), f);
    return result;
  }

  Data<std::complex<T>, N> data_;  ///< FFT coefficients, in bin order.
};

}  // namespace signal_processing

#endif  // PCSC_PROJECT_DATA_SPECTRUM_H_
