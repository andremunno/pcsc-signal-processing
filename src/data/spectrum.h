//
// Created by Georges on 11/24/2026.
//

#ifndef PCSC_PROJECT_DATA_SPECTRUM_H_
#define PCSC_PROJECT_DATA_SPECTRUM_H_

#include <algorithm>
#include <cassert>
#include <complex>
#include <concepts>
#include <cstddef>
#include <utility>

#include "data.h"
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

 private:
  Data<std::complex<T>, N> data_;
  template <typename F>
  Data<T, N> ApplyElementWise(F f) const {
    Data<T, N> result(data_.shape());
    std::transform(data_.begin(), data_.end(), result.begin(), f);
    return result;
  }
};
}  // namespace signal_processing
#endif  // PCSC_PROJECT_DATA_SPECTRUM_H_
