/// @file
/// @brief The result of analysis, ready to be plotted

#ifndef PCSC_PROJECT_DATA_SERIES_H_
#define PCSC_PROJECT_DATA_SERIES_H_

#include <cassert>
#include <span>
#include <utility>
#include <vector>

#include "data/plot_labels.h"

namespace signal_processing {
/// @brief A list of (x,y) points with labels, produced by an Analysis and
/// displayed by an Output
///
/// It owns its data. The vectors are moved in at construction and are read only
/// after that.
class Series {
 public:
  /// @brief Creates a series from its points and labels.
  /// @param x Horizontal coordinates of the points (which is moved in)
  /// @param y vertical coordinate of the points (which is also moved in). It
  /// must have the same length as @p x (checked by assert)
  /// @param label Title and axis names of the plot (which is also moved in)
  Series(std::vector<double> x, std::vector<double> y, PlotLabels label)
      : x_values_(std::move(x)),
        y_values_(std::move(y)),
        label_(std::move(label)) {
    assert((x_values_.size() == y_values_.size()) &&
           "x and y must be the same size");
  }

  /// @brief Return the horizontal coordinate
  /// @return read only view of the x values. The Series keeps ownership.
  std::span<const double> x_values() const { return x_values_; }

  /// @brief Return the the vertical coordinate
  /// @return Read only view of the y values. The Series keeps ownership
  std::span<const double> y_values() const { return y_values_; }

  /// @brief Return the title and axis names
  /// @return Read only reference to the labels
  const PlotLabels& label() const { return label_; }

 private:
  std::vector<double> x_values_; ///< Horizontal coordinates
  std::vector<double> y_values_; ///< Vertical coordinates, same length as x
  PlotLabels label_; ///< Title and axis names
};
}  // namespace signal_processing

#endif  // PCSC_PROJECT_DATA_SERIES_H_