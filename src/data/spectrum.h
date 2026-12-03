//
// Created by Georges on 11/24/2026.
//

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
template <std::floating_point T, std::size_t N>
class Spectrum {
 public:
  explicit Spectrum(Data<std::complex<T>, N> data) : data_(std::move(data)) {}

  Data<T, N> Magnitude() const {
    auto abs_lambda = [](std::complex<T> v) { return std::abs(v); };
    return ApplyElementWise(abs_lambda);
  }

  Data<T, N> Phase() const {
    auto arg_lambda = [](std::complex<T> v) { return std::arg(v); };
    return ApplyElementWise(arg_lambda);
  }

  T Frequency(std::size_t axis, std::size_t k) const {
    assert(axis < N && "axis out of bounds");
    const auto &shape_vect = data_.shape();
    std::size_t const n = shape_vect[axis];
    assert(k < n && "Number of bins out of bounds");
    if (k <= n / 2) return static_cast<T>(k) / n;
    return (static_cast<T>(k) - static_cast<T>(n)) / n;
  }

  Data<std::complex<T>, N> TakeData() { return std::move(data_); }

  Data<T, N> RadialFrequencies() const {
    Data<T, N> result(data_.shape());
    for (std::size_t i = 0; i < data_.size(); ++i) {
      std::array<std::size_t, N> index = data_.MultiIndex(i);
      T sum_of_squares = T{0};
      for (std::size_t axis = 0; axis < N; ++axis) {
        const T f = Frequency(axis, index[axis]);
        sum_of_squares += f * f;
      }
      result(index) = std::sqrt(sum_of_squares);
    }
    return result;
  }

  void Scale(const Data<T, N> &gains) {
    assert(gains.shape() == data_.shape());
    std::transform(data_.begin(), data_.end(), gains.begin(), data_.begin(),
                   [](const std::complex<T> &c, const T g) { return c * g; });
  }

 private:
  template <std::invocable<std::complex<T>> F>
  Data<T, N> ApplyElementWise(F f) const {
    Data<T, N> result(data_.shape());
    std::transform(data_.begin(), data_.end(), result.begin(), f);
    return result;
  }

  Data<std::complex<T>, N> data_;
};

}  // namespace signal_processing

#endif  // PCSC_PROJECT_DATA_SPECTRUM_H_
