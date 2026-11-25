//
// Created by Georges on 11/24/2026.
//

#ifndef PCSC_PROJECT_SPECTRUM_H
#define PCSC_PROJECT_SPECTRUM_H
#include <cmath>
#include <complex>

#include "data.h"

namespace signal_processing {
template <std::size_t N>
class Spectrum : public Data<std::complex<double>, N> {
 public:
  explicit Spectrum(std::array<std::size_t, N> shape)
      : Data<std::complex<double>, N>(shape) {}

  Data<double, N> Magnitude() const {
    Data<double, N> magnitude = Data<double, N>(this->shape());
    for (std::size_t i = 0; i < this->size(); ++i) {
      magnitude.values()[i] = std::abs(this->values()[i]);
    }
    return magnitude;
  }

  Data<double, N> Phase() const {
    Data<double, N> phase = Data<double, N>(this->shape());
    for (std::size_t i = 0; i < this->size(); ++i) {
      phase.values()[i] = std::arg(this->values()[i]);
    }
    return phase;
  }

  double Frequency(std::size_t axis, std::size_t k) const {
    std::size_t entries = this->shape()[axis];
    if (k == 0) {
      return 0;
    } else if (double(k) <= entries / 2) {
      return double(k) / entries;
    } else {
      return (double(k) - double(entries)) / entries;
    }
  }
};
}  // namespace signal_processing
#endif  // PCSC_PROJECT_SPECTRUM_H
