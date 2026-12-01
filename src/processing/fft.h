/// @file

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

namespace internal {

template <std::floating_point T>
void NormalizeInverse(std::span<std::complex<T>> data, std::size_t count) {
  for (std::complex<T>& value : data) {
    value /= static_cast<T>(count);
  }
}

template <std::floating_point T>
void DirectDft(std::span<std::complex<T>> data, T sign) {
  const std::size_t n = data.size();
  std::vector<std::complex<T>> result(n);
  for (std::size_t k = 0; k < n; ++k) {
    std::complex<T> sum = {0};
    for (std::size_t j = 0; j < n; ++j) {
      const T theta = sign * 2 * std::numbers::pi_v<T> * static_cast<T>(j) *
                      static_cast<T>(k) / static_cast<T>(n);
      sum += data[j] * std::polar(T{1}, theta);
    }
    result[k] = sum;
  }
  std::copy(result.begin(), result.end(), data.begin());
}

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

template <std::floating_point T, std::size_t N>
void TransformAlongAxis(Data<std::complex<T>, N>& data, std::size_t axis,
                        T sign) {
  const std::size_t stride = data.Stride(axis);
  const std::size_t length = data.shape()[axis];
  if (length == 0) return;
  const std::span<std::complex<T>> values = data.values();
  std::vector<std::complex<T>> line(length);
  for (std::size_t f = 0; f < data.size(); ++f) {
    if ((f / stride) % length != 0) continue;
    for (std::size_t i = 0; i < length; ++i) {
      line[i] = values[f + i * stride];
    }
    Transform<T>(line, sign);
    for (std::size_t i = 0; i < length; ++i) {
      values[f + i * stride] = line[i];
    }
  }
}

template <std::size_t Axis, std::floating_point T, std::size_t N>
void TransformAxes(Data<std::complex<T>, N>& data, T sign) {
  TransformAlongAxis(data, Axis, sign);
  if constexpr (Axis + 1 < N) {
    TransformAxes<Axis + 1>(data, sign);
  }
}

}  // namespace internal

template <std::floating_point T>
void Forward1D(std::span<std::complex<T>> data) {
  internal::Transform(data, T{-1});
}

template <std::floating_point T>
void Inverse1D(std::span<std::complex<T>> data) {
  internal::Transform(data, T{1});
  internal::NormalizeInverse(data, data.size());
}

template <std::floating_point T, std::size_t N>
void Forward(Data<std::complex<T>, N>& data) {
  internal::TransformAxes<0>(data, T{-1});
}

template <std::floating_point T, std::size_t N>
void Inverse(Data<std::complex<T>, N>& data) {
  internal::TransformAxes<0>(data, T{1});
  internal::NormalizeInverse(data.values(), data.size());
}

}  // namespace signal_processing::fft

#endif PCSC_PROJECT_PROCESSING_FFT_H_