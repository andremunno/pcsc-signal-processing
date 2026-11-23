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
  static_assert(N > 0, "N must be greater than 0");
 public:
  explicit data(std::array<std::size_t, N> shape) : shape_(shape) {
    std::size_t num_elements =
        std::accumulate(std::begin(shape), std::end(shape), std::size_t{1},
                        std::multiplies<>());
    data_.resize(num_elements);
  }

  T& operator()(const std::array<std::size_t, N>& index) {
    return data_[FlatIndex(index)];
  }

  const T& operator()(const std::array<std::size_t, N>& index) const {
    return data_[FlatIndex(index)];
  }

  [[nodiscard]] const std::array<std::size_t, N>& shape() const { return shape_; }

  [[nodiscard]] std::size_t size() const { return data_.size(); }

  [[nodiscard]] std::span<T> values() { return std::span<T>(data_); }

  [[nodiscard]] std::span<const T> values() const { return std::span<const T>(data_); }

  [[nodiscard]] std::span<T> Line(const std::array<std::size_t, N - 1>& index) {
    std::array<std::size_t, N> full_index{};
    std::copy(index.begin(), index.end(), full_index.begin());
    std::size_t start = FlatIndex(full_index);
    return values().subspan(start, shape_[N - 1]);
  }

  [[nodiscard]] std::span<const T> Line(const std::array<std::size_t, N - 1>& index) const {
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

  std::size_t FlatIndex(const std::array<std::size_t, N>& index) const {
    std::size_t position = 0;
    for (std::size_t j = 0; j < N; j++) {
      position = position * shape_[j] + index[j];
    }
    return position;
  }
};
}  // namespace signal_processing
#endif  // PCSC_PROJECT_DATA_H_