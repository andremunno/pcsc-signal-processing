/// @file
/// @brief Data class

#ifndef PCSC_PROJECT_DATA_H_
#define PCSC_PROJECT_DATA_H_
#include <algorithm>
#include <array>
#include <cstddef>
#include <functional>
#include <numeric>
#include <span>
#include <vector>

namespace signal_processing {

/// @tparam T : type of the entries of the data (couplex double, double, float,
/// etc)
/// @tparam N : number of dimensions
/// The data type is what most of the algorithms take as input and give back as
/// output. It is a flattened version of the original object. Ex: make the image
/// a rank 3 Tensor
///
template <typename T, std::size_t N>
class data {
 public:
  explicit data(std::array<std::size_t, N> shape) : shape_(shape) {
    std::size_t num_elements =
        std::accumulate(std::begin(shape), std::end(shape), std::size_t{1},
                        std::multiplies<>());
    data_.resize(num_elements);
  }

  T& operator()(std::array<std::size_t, N> index) {
    return data_[FlatIndex(index)];
  }

  const T& operator()(std::array<std::size_t, N> index) const {
    return data_[FlatIndex(index)];
  }

  const std::array<std::size_t, N>& shape() const { return shape_; }

  std::size_t size() const { return data_.size(); }

  std::span<T> values() { return std::span<T>(data_); }

  std::span<const T> values() const { return std::span<const T>(data_); }

  std::span<T> Line(std::array<std::size_t, N - 1> index) {
    std::array<std::size_t, N> full_index{};
    std::copy(index.begin(), index.end(), full_index.begin());
    std::size_t start = FlatIndex(full_index);
    return values().subspan(start, shape_[N - 1]);
  }

  std::span<const T> Line(std::array<std::size_t, N - 1> index) const {
    std::array<std::size_t, N> full_index{};
    std::copy(index.begin(), index.end(), full_index.begin());
    std::size_t start = FlatIndex(full_index);
    return values().subspan(start, shape_[N - 1]);
  }

  auto begin() { return data_.begin(); }

  auto end() { return data_.end(); }

  auto begin() const { return data_.begin(); }

  auto end() const { return data_.end(); }

 private:
  std::vector<T> data_;
  std::array<std::size_t, N> shape_;
  /// TODO: replace FlatIndex with O(N) Horner's scheme instead of O(N^2) loop
  std::size_t FlatIndex(std::array<std::size_t, N> index) const {
    std::size_t position = 0;
    for (std::size_t j = 0; j < N; j++) {
      std::size_t adder = 1;
      for (std::size_t k = j + 1; k < N; k++) {
        adder *= shape_[k];
      }
      position += (adder * index[j]);
    }
    return position;
  }
};

}  // namespace signal_processing

#endif  // PCSC_PROJECT_DATA_H_