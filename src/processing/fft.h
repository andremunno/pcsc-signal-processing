/// @file
/// @brief Fast Fourier transform of 1D spans and of N-dimensional Data
///
/// Conventions: for a sequence @f$ x_0, \dots, x_{n-1} @f$ the forward
/// transform is
/// @f[
///   X_k = \sum_{j=0}^{n-1} x_j \, e^{-2 \pi i \, jk/n},
///   \qquad k = 0, \dots, n-1,
/// @f]
/// and the inverse transform is
/// @f[
///   x_j = \frac{1}{n} \sum_{k=0}^{n-1} X_k \, e^{+2 \pi i \, jk/n}.
/// @f]
/// The factor @f$ 1/n @f$ is applied only by the inverse, so that
/// Inverse(Forward(x)) gives back x. All the functions work in place.

#ifndef PCSC_PROJECT_PROCESSING_FFT_H_
#define PCSC_PROJECT_PROCESSING_FFT_H_
#include <algorithm>
#include <complex>
#include <concepts>
#include <cstddef>
#include <numbers>
#include <span>
#include <vector>

#include "data/data.h"

namespace signal_processing::fft {

/// Building blocks of the transform. Not meant to be used directly: call
/// Forward, Inverse, Forward1D or Inverse1D instead.
namespace internal {

/// @brief Divides every value by @p count (the @f$ 1/n @f$ of the inverse)
/// @param data Values to divide, in place
/// @param count Number of values of the transform (total size for N axes)
template <std::floating_point T>
void NormalizeInverse(std::span<std::complex<T>> data, std::size_t count) {
  for (std::complex<T>& value : data) {
    value /= static_cast<T>(count);
  }
}

/// @brief Discrete Fourier transform computed from its definition
///
/// Computes, for every k,
/// @f[
///   X_k = \sum_{j=0}^{n-1} x_j \, e^{\, s \, 2 \pi i \, jk/n}
/// @f]
/// where @f$ s @f$ is @p sign. The result is not divided by @f$ n @f$.
/// Costs @f$ O(n^2) @f$ operations: used only for odd lengths, which the
/// radix-2 algorithm cannot split.
/// @param data Values to transform, replaced by the result
/// @param sign -1 for the forward transform, +1 for the inverse
template <std::floating_point T>
void DirectDft(std::span<std::complex<T>> data, T sign) {
  const std::size_t n = data.size();
  // Every X_k needs all the original x_j: the result is built in a separate
  // buffer and copied back at the end
  std::vector<std::complex<T>> result(n);
  for (std::size_t k = 0; k < n; ++k) {
    std::complex<T> sum = {0};
    for (std::size_t j = 0; j < n; ++j) {
      const T theta = sign * 2 * std::numbers::pi_v<T> * static_cast<T>(j) *
                      static_cast<T>(k) / static_cast<T>(n);
      // std::polar returns a complex number with modulus rho and phase theta
      sum += data[j] * std::polar(T{1}, theta);
    }
    result[k] = sum;
  }
  std::copy(result.begin(), result.end(), data.begin());
}

/// @brief Recursive radix-2 FFT (Cooley-Tukey), not normalised
///
/// With @f$ w = e^{\, s \, 2 \pi i / n} @f$, the transform is
/// @f$ X_k = \sum_{j} x_j w^{jk} @f$. For an even length, the sum is split
/// into the samples of even index (@f$ j = 2m @f$) and of odd index
/// (@f$ j = 2m + 1 @f$):
/// @f[
///   X_k = \sum_{m=0}^{n/2-1} x_{2m} (w^2)^{mk}
///       + w^k \sum_{m=0}^{n/2-1} x_{2m+1} (w^2)^{mk} = E_k + w^k O_k.
/// @f]
/// @f$ E @f$ and @f$ O @f$ are transforms of length @f$ n/2 @f$ (since
/// @f$ w^2 @f$ is the root of unity of order @f$ n/2 @f$), computed
/// recursively. They have period @f$ n/2 @f$ and @f$ w^{n/2} = -1 @f$, so one
/// product @f$ w^k O_k @f$ gives two coefficients (the "butterfly"):
/// @f[
///   X_k = E_k + w^k O_k, \qquad X_{k+n/2} = E_k - w^k O_k,
///   \qquad k = 0, \dots, n/2 - 1.
/// @f]
/// An odd length falls back to DirectDft. Costs @f$ O(n \log n) @f$ when
/// @f$ n @f$ is a power of 2: @f$ \log_2 n @f$ levels of @f$ n/2 @f$
/// butterflies each.
/// @param data Values to transform, replaced by the result
/// @param sign -1 for the forward transform, +1 for the inverse
template <std::floating_point T>
void Transform(std::span<std::complex<T>> data, T sign) {
  const std::size_t n = data.size();
  if (n <= 1) return;
  if (n % 2 == 1) {
    DirectDft(data, sign);
    return;
  }
  std::vector<std::complex<T>> even(n / 2);
  std::vector<std::complex<T>> odd(n / 2);
  for (std::size_t m = 0; m < n / 2; ++m) {
    even[m] = data[2 * m];
    odd[m] = data[2 * m + 1];
  }
  Transform<T>(even, sign);
  Transform<T>(odd, sign);
  for (std::size_t k = 0; k < n / 2; ++k) {
    const T angle = sign * 2 * static_cast<T>(std::numbers::pi) *
                    static_cast<T>(k) / static_cast<T>(n);
    const std::complex<T> t = std::polar(T{1}, angle) * odd[k];
    data[k] = even[k] + t;
    data[k + n / 2] = even[k] - t;
  }
}

/// @brief Transforms every line of @p data along one axis
///
/// A multi-dimensional transform is a sequence of 1D transforms, one axis at
/// a time. Data::ForEachLine hands every line over as a contiguous span, so
/// this function does not need to know how the values are laid out in memory.
/// @param data Values to transform, in place
/// @param axis Axis along which the lines are taken
/// @param sign -1 for the forward transform, +1 for the inverse
template <std::floating_point T, std::size_t N>
void TransformAlongAxis(Data<std::complex<T>, N>& data, std::size_t axis,
                        T sign) {
  data.ForEachLine(axis, [sign](std::span<std::complex<T>> line) {
    Transform<T>(line, sign);
  });
}

/// @brief Transforms @p data along every axis, one after the other
///
/// The order of the axes does not change the result: the N-dimensional
/// transform is separable.
/// @param data Values to transform, in place
/// @param sign -1 for the forward transform, +1 for the inverse
template <std::floating_point T, std::size_t N>
void TransformAxes(Data<std::complex<T>, N>& data, T sign) {
  for (std::size_t axis = 0; axis < N; ++axis) {
    TransformAlongAxis(data, axis, sign);
  }
}

}  // namespace internal

/// @brief Forward transform of a 1D sequence, in place
/// @param data Values @f$ x_j @f$, replaced by the coefficients @f$ X_k @f$
template <std::floating_point T>
void Forward1D(std::span<std::complex<T>> data) {
  internal::Transform(data, T{-1});
}

/// @brief Inverse transform of a 1D sequence, in place (divided by @f$ n @f$)
/// @param data Coefficients @f$ X_k @f$, replaced by the values @f$ x_j @f$
template <std::floating_point T>
void Inverse1D(std::span<std::complex<T>> data) {
  internal::Transform(data, T{1});
  internal::NormalizeInverse(data, data.size());
}

/// @brief Forward transform of N-dimensional data, in place
///
/// The 1D transform is applied along every axis in turn.
/// @param data Values, replaced by the Fourier coefficients
template <std::floating_point T, std::size_t N>
void Forward(Data<std::complex<T>, N>& data) {
  internal::TransformAxes(data, T{-1});
}

/// @brief Inverse transform of N-dimensional data, in place
///
/// The result is divided by the total number of values (the product of the
/// sizes of all the axes).
/// @param data Fourier coefficients, replaced by the values
template <std::floating_point T, std::size_t N>
void Inverse(Data<std::complex<T>, N>& data) {
  internal::TransformAxes(data, T{1});
  internal::NormalizeInverse(data.values(), data.size());
}

}  // namespace signal_processing::fft

#endif  // PCSC_PROJECT_PROCESSING_FFT_H_
