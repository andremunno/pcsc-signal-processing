/// @file
/// @brief Data class

#ifndef PCSC_PROJECT_DATA_H_
#define PCSC_PROJECT_DATA_H_
#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <functional>
#include <numeric>
#include <span>
#include <vector>

#include "data/scalar.h"

namespace signal_processing {

/// @tparam T : type of the entries of the data (couplex double, double, float,
/// etc)
/// @tparam N : number of dimensions
/// The data type is what most of the algorithms take as input and give back as
/// output. It is a flattened version of the original object. Ex: make the image
/// a rank 3 Tensor
///
template <Scalar T, std::size_t N>
class Data {
  static_assert(N > 0, "N must be greater than 0");

 public:
  explicit Data(std::array<std::size_t, N> shape) : shape_(shape) {
    std::size_t num_elements =
        std::accumulate(std::begin(shape), std::end(shape), std::size_t{1},
                        std::multiplies<>());
    data_.resize(num_elements);
  }

  T& operator()(const std::array<std::size_t, N> index) {
    return data_[FlatIndex(index)];
  }

  const T& operator()(const std::array<std::size_t, N> index) const {
    return data_[FlatIndex(index)];
  }

  const std::array<std::size_t, N>& shape() const { return shape_; }

  std::size_t size() const { return data_.size(); }

  std::size_t Stride(std::size_t axis) const {
    assert(axis < N);
    return std::accumulate(shape_.begin() + axis + 1, shape_.end(),
                           std::size_t{1}, std::multiplies<>());
  }

  std::span<T> values() { return std::span<T>(data_); }

  std::span<const T> values() const { return std::span<const T>(data_); }

  std::span<T> Line(const std::array<std::size_t, N - 1> index) {
    std::size_t start = LineStart(index);
    return values().subspan(start, shape_[N - 1]);
  }

  std::span<const T> Line(const std::array<std::size_t, N - 1> index) const {
    std::size_t start = LineStart(index);
    return values().subspan(start, shape_[N - 1]);
  }

  std::array<std::size_t, N> MultiIndex(std::size_t flat) const {
    std::array<std::size_t, N> index{};
    assert(flat < size());
    for (std::size_t axis = 0; axis < N; axis++) {
      index[axis] = (flat / Stride(axis)) % shape_[axis];
    }
    return index;
  }

  auto begin() { return data_.begin(); }

  auto end() { return data_.end(); }

  auto begin() const { return data_.begin(); }

  auto end() const { return data_.end(); }

 private:
  std::array<std::size_t, N> shape_;
  std::vector<T> data_;

  std::size_t FlatIndex(const std::array<std::size_t, N> index) const {
    for (std::size_t i = 0; i < N; i++) assert(index[i] < shape_[i]);
    std::size_t position = 0;
    for (std::size_t j = 0; j < N; j++) {
      position = position * shape_[j] + index[j];
    }
    return position;
  }

  std::size_t LineStart(const std::array<std::size_t, N - 1> index) const {
    std::array<std::size_t, N> full_index{};
    std::copy(index.begin(), index.end(), full_index.begin());
    return FlatIndex(full_index);
  }
};
}  // namespace signal_processing

#endif  // PCSC_PROJECT_DATA_H_