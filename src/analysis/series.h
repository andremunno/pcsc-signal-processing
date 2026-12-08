/// @file
/// @brief The result of analysis, ready to be plotted

#ifndef PCSC_PROJECT_ANALYSIS_SERIES_H_
#define PCSC_PROJECT_ANALYSIS_SERIES_H_

#include <cassert>
#include <span>
#include <utility>
#include <vector>

namespace signal_processing {
/// @brief A list of (x,y), produced by an Analysis and displayed by an Output
///
/// It is one curve inside a Plot.
///
/// It owns its data. The vectors are moved in at construction and are read only
/// after that.
class Series {
 public:
  /// @brief Creates a series from its points.
  /// @param x Horizontal coordinates of the points (which is moved in)
  /// @param y vertical coordinate of the points (which is also moved in). It
  /// must have the same length as @p x (checked by assert)
  Series(std::vector<double> x, std::vector<double> y)
      : x_values_(std::move(x)), y_values_(std::move(y)) {
    assert((x_values_.size() == y_values_.size()) &&
           "x and y must be the same size");
  }

  /// @brief Return the horizontal coordinate
  /// @return read only view of the x values. The Series keeps ownership.
  std::span<const double> x_values() const { return x_values_; }

  /// @brief Return the vertical coordinate
  /// @return Read only view of the y values. The Series keeps ownership
  std::span<const double> y_values() const { return y_values_; }

 private:
  std::vector<double> x_values_;  ///< Horizontal coordinates
  std::vector<double> y_values_;  ///< Vertical coordinates, same length as x
};
}  // namespace signal_processing

#endif  // PCSC_PROJECT_ANALYSIS_SERIES_H_