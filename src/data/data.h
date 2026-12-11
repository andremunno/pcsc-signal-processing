/// @file
/// @brief N dimensional array stored as an std::vector, the basic container of
/// this project

#ifndef PCSC_PROJECT_DATA_H_
#define PCSC_PROJECT_DATA_H_
#include <algorithm>
#include <array>
#include <cassert>
#include <concepts>
#include <cstddef>
#include <functional>
#include <numeric>
#include <span>
#include <vector>

#include "data/scalar.h"

namespace signal_processing {

/// @brief N dimensional array of scalar values
///
/// It holds 1 channel of a signal (an image signal for N = 2, a sound for N =
/// 1) or of a spectrum. The values live in a std::vector in row order.

template <Scalar T, std::size_t N>
class Data {
  static_assert(N > 0, "N must be greater than 0");

 public:
  /// @brief Creates a data of a given shape, with every entry set to 0.
  /// @param shape the total number of entries in each dimension. The total
  /// number of entries would be the product of the entries of shape
  explicit Data(std::array<std::size_t, N> shape) : shape_(shape) {
    std::size_t num_elements =
        std::accumulate(std::begin(shape), std::end(shape), std::size_t{1},
                        std::multiplies<>());
    data_.resize(num_elements);
  }

  /// @brief Access the entry of the N dimensional array
  /// @param index array with N entries (1 for each dimension of the N
  /// dimensional array). Each entry must be smaller than the size of its
  /// dimension (checked by assert).
  /// @return reference to the entry in the flattened vector, which can be
  /// modified.
  T& operator()(const std::array<std::size_t, N> index) {
    return data_[FlatIndex(index)];
  }

  /// @brief Access the entry of the N dimensional array (read only)
  /// @param index array with N entries (1 for each dimension of the N
  /// dimensional array). Each entry must be smaller than the size of its
  /// dimension (checked by assert).
  /// @return Read only reference to the entry in the flattened vector.
  const T& operator()(const std::array<std::size_t, N> index) const {
    return data_[FlatIndex(index)];
  }

  /// @brief Return the size of each axis.
  /// @return Read only reference to the N dimensions sizes.
  const std::array<std::size_t, N>& shape() const { return shape_; }

  /// @brief Return the total number of entries
  /// @return Total number of entries in the flattened vector
  std::size_t size() const { return data_.size(); }

  /// @brief Return the distance, in the flattened vector, between two
  /// neighboring entries in the N dimensional array, along a certain dimension
  ///
  /// Moving by one step along @p axis moves by Stride(axis) positions in
  /// the flattened vector. The last axis always has stride 1.
  /// @param axis Axis number which is smaller than N. Checked by assert.
  /// @return Product of the sizes of all axes after @p axis.
  std::size_t Stride(std::size_t axis) const {
    assert(axis < N);
    return std::accumulate(shape_.begin() + axis + 1, shape_.end(),
                           std::size_t{1}, std::multiplies<>());
  }

  /// @brief Returns a view over all entries, in row major order
  /// @return Modifiable span of size() entries. The data keeps ownership.
  std::span<T> values() { return std::span<T>(data_); }

  /// @brief Return a view over all entries, in row major order
  /// @return Read only span of size() entries. The data keeps ownership.
  std::span<const T> values() const { return std::span<const T>(data_); }

  /// @brief Return a view over one line along the last axis.
  ///
  /// For an image (so with N = 2), Line({r}) is just row r
  /// @param index entries of the coordinates of the first N-1 dimensions. Each
  /// must be smaller in size than the number of entries in its dimensions.
  /// Checked by assert.
  /// @return Modifiable span of shape()[N-1]
  std::span<T> Line(const std::array<std::size_t, N - 1> index) {
    std::size_t start = LineStart(index);
    return values().subspan(start, shape_[N - 1]);
  }

  /// @brief Return a read only view over one line along the last axis.
  ///
  /// For an image (so with N = 2), Line({r}) is just row r
  /// @param index entries of the coordinates of the first N-1 dimensions. Each
  /// must be smaller in size than the number of entries in its dimensions.
  /// Checked by assert.
  /// @return Read only span of shape()[N-1]
  std::span<const T> Line(const std::array<std::size_t, N - 1> index) const {
    std::size_t start = LineStart(index);
    return values().subspan(start, shape_[N - 1]);
  }

  /// @brief Converts a position in the flattened vector back to a N dimensional
  /// index.
  ///
  /// Inverse of the operator(). For an image of shape {3,4}, MultiIndex(5)
  /// returns {1,1}
  /// @param flat Position in values(), smaller than size() (checked by assert)
  /// @return Index along each of the N axes
  std::array<std::size_t, N> MultiIndex(std::size_t flat) const {
    assert(flat < size());
    std::array<std::size_t, N> index{};
    for (std::size_t i = 0; i <= N - 1;
         ++i) {  // std::size_t can never be negative so we cant force the
                 // condition >=0 in the for loop (it is always true)
      std::size_t axis = N - 1 - i;
      index[axis] = flat % shape_[axis];
      flat = flat / shape_[axis];
    }
    return index;
  }

  /// @brief Applies a function to every line along one axis, in place
  ///
  /// A line is the set of entries whose indices differ only along @p axis:
  /// for an image, axis 1 gives the rows and axis 0 the columns. Along any
  /// axis but the last, the entries of a line are Stride(axis) apart in
  /// memory, so each line is copied into a contiguous buffer, passed to
  /// @p function, and copied back. The buffer is allocated once and reused
  /// for every line.
  /// @param axis Axis of the lines, smaller than N (checked by assert)
  /// @param function Called once per line with a span of shape()[axis]
  /// entries, which it may modify
  template <std::invocable<std::span<T>> F>
  void ForEachLine(std::size_t axis, F function) {
    assert(axis < N);
    const std::size_t stride = Stride(axis);
    const std::size_t length = shape_[axis];
    if (length == 0) return;
    // allocate buffer where to work
    std::vector<T> line(length);  // creates a vector called line with length
                                  // entries all set to 0
    // Each line is reached from its first entry (index 0 along axis); its
    // other entries follow stride apart. The first entries come in groups of
    // stride consecutive positions, and a new group starts every
    // stride * length positions. Example, a 3 x 4 image (positions 0 to 11):
    //   axis 1 (rows):    stride 1, length 4, first entries 0, 4, 8
    //   axis 0 (columns): stride 4, length 3, first entries 0, 1, 2, 3
    const std::size_t block = stride * length;
    for (std::size_t block_start = 0; block_start < size();
         block_start += block) {
      for (std::size_t offset = 0; offset < stride; ++offset) {
        const std::size_t first = block_start + offset;  // first entry
        for (std::size_t i = 0; i < length; ++i) {
          line[i] = data_[first + i * stride];
        }
        function(std::span<T>(line));
        for (std::size_t i = 0; i < length; ++i) {
          data_[first + i * stride] = line[i];
        }
      }
    }
  }

  /// @brief Return an iterator to the first entry (row-major order)
  ///
  /// Together with end(), lets data be used in for loops and some STL
  /// algorithms
  /// @return Modifiable iterator to the first entry
  auto begin() { return data_.begin(); }

  /// @brief Return an iterator past the last entry
  /// @return Modifiable iterator one past the last entry.
  auto end() { return data_.end(); }

  /// @brief Returns a read only iterator to the first entry (row major order)
  /// @return Read only iterator to the first entry.
  auto begin() const { return data_.begin(); }

  /// @brief Return a read only iterator past the last entry
  /// @return Read only iterator past the last entry.
  auto end() const { return data_.end(); }

 private:
  std::array<std::size_t, N> shape_;  ///< size of each axis
  std::vector<T> data_;  ///< All values, flattened in row major order

  /// @brief Converts a multi dimensional index to a position in the flattened
  /// vector (row major order)
  /// @param index One entry per dimension. Each must be smaller than the number
  /// of entries in that dimension (checked by assert)
  /// @return Position of the entry in data_ (the flattened vector)
  std::size_t FlatIndex(const std::array<std::size_t, N> index) const {
    for (std::size_t i = 0; i < N; ++i) assert(index[i] < shape_[i]);
    std::size_t position = 0;
    for (std::size_t j = 0; j < N; ++j) {
      position = position * shape_[j] + index[j];
    }
    return position;
  }

  /// @brief Compute where a line along the last axis starts in the flat
  /// storage.
  /// @param index coordinate entries along the first N-1 dimensions.
  /// @return Position in the data_ (flattened vector) of the line's first entry
  /// (last coordinate entry, and that coordinate entry is 0)
  std::size_t LineStart(const std::array<std::size_t, N - 1> index) const {
    std::array<std::size_t, N> full_index{};
    std::copy(index.begin(), index.end(), full_index.begin());
    return FlatIndex(full_index);
  }
};
}  // namespace signal_processing

#endif  // PCSC_PROJECT_DATA_H_