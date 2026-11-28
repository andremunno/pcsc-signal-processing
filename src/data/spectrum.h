//
// Created by Georges on 11/24/2026.
//

#ifndef PCSC_PROJECT_DATA_SPECTRUM_H_
#define PCSC_PROJECT_DATA_SPECTRUM_H_

#include <array>
#include <concepts>
#include <cstddef>
#include <cmath>
#include <complex>

#include "data/data.h"

namespace signal_processing {
template <std::floating_point T, std::size_t N>
class Spectrum : public Data<std::complex<T>, N> {
 public:
  explicit Spectrum(std::array<std::size_t, N> shape)
      : Data<std::complex<T>, N>(shape) {}

  Data<T, N> Magnitude() const {
    Data<T, N> magnitude = Data<T, N>(this->shape()); // use this because Spectrum is N and T templated
    for (std::size_t i = 0; i < this->size(); ++i) {
      magnitude.values()[i] = std::abs(this->values()[i]);
    }
    return magnitude;
  }

  Data<T, N> Phase() const {
    Data<T, N> phase = Data<T, N>(this->shape());
    for (std::size_t i = 0; i < this->size(); ++i) {
      phase.values()[i] = std::arg(this->values()[i]);
    }
    return phase;
  }

  T Frequency(std::size_t axis, std::size_t k) const {
    std::size_t entries = this->shape()[axis];
    if (static_cast<T>(k) <= entries / 2) {
      return static_cast<T>(k) / entries;
    } else {
      return (static_cast<T>(k) - static_cast<T>(entries)) / entries;
    }
  }
};
}  // namespace signal_processing
#endif  // PCSC_PROJECT_DATA_SPECTRUM_H_
