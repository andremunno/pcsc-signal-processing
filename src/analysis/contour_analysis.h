/// @file
/// @brief ContourAnalysis: draws the contour lines of an image at one level,
/// on top of the image (marching squares)

#ifndef PCSC_PROJECT_ANALYSIS_CONTOUR_ANALYSIS_H_
#define PCSC_PROJECT_ANALYSIS_CONTOUR_ANALYSIS_H_

#include <algorithm>
#include <array>
#include <concepts>
#include <cstddef>
#include <iomanip>
#include <limits>
#include <span>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "analysis/analysis.h"
#include "analysis/histogram.h"
#include "analysis/plot.h"
#include "analysis/plot_labels.h"
#include "analysis/series.h"
#include "data/data.h"

namespace signal_processing {
/// Details of the contour computation, kept outside the class so that they can
/// be tested on their own. Not meant to be used by the rest of the program.
namespace internal {

/// @brief Sides of a cell, where a contour line can enter or leave it
enum class Edge { kTop, kRight, kBottom, kLeft };

/// @brief Marching squares case of one cell of 2x2 pixels
///
/// Each corner is one bit, numbered clockwise from the top left corner:
/// top left = 1, top right = 2, bottom right = 4, bottom left = 8. A bit is set
/// when the corner is at or above the level.
/// @param top_left,top_right,bottom_right,bottom_left Values of the corners
/// @param level Level of the contour
/// @return A number from 0 (all corners below) to 15 (all corners above)
inline int CellCase(double top_left, double top_right, double bottom_right,
                    double bottom_left, double level) {
  int cell_case = 0;
  if (top_left >= level) {
    cell_case |= 1;
  }
  if (top_right >= level) {
    cell_case |= 2;
  }
  if (bottom_right >= level) {
    cell_case |= 4;
  }
  if (bottom_left >= level) {
    cell_case |= 8;
  }
  return cell_case;
}

/// @brief Pairs of sides joined by the contour, for each of the 16 cases
///
/// Most cases have one segment. Cases 5 and 10 (two opposite corners above
/// the level) have two segments; the table gives the version where the two
/// corners above the level are separated. Cases 0 and 15 have no segment.
/// Built at compile time and shared by every call (static storage, no copy).
// inline constexpr: one table for the whole program, so that every instance
// of MarchingSquares (one per .cpp that uses it) reads the same object
inline constexpr std::array<std::array<std::pair<Edge, Edge>, 2>, 16>
    kCaseSegments = {{
        {},                                                            // 0
        {{{Edge::kLeft, Edge::kTop}}},                                 // 1
        {{{Edge::kTop, Edge::kRight}}},                                // 2
        {{{Edge::kLeft, Edge::kRight}}},                               // 3
        {{{Edge::kRight, Edge::kBottom}}},                             // 4
        {{{Edge::kLeft, Edge::kTop}, {Edge::kRight, Edge::kBottom}}},  // 5
        {{{Edge::kTop, Edge::kBottom}}},                               // 6
        {{{Edge::kLeft, Edge::kBottom}}},                              // 7
        {{{Edge::kLeft, Edge::kBottom}}},                              // 8
        {{{Edge::kTop, Edge::kBottom}}},                               // 9
        {{{Edge::kTop, Edge::kRight}, {Edge::kLeft, Edge::kBottom}}},  // 10
        {{{Edge::kRight, Edge::kBottom}}},                             // 11
        {{{Edge::kLeft, Edge::kRight}}},                               // 12
        {{{Edge::kTop, Edge::kRight}}},                                // 13
        {{{Edge::kLeft, Edge::kTop}}},                                 // 14
        {},                                                            // 15
    }};

/// @brief Number of segments of each case (0, 1 or 2)
inline constexpr std::array<int, 16> kNumSegments = {0, 1, 1, 1, 1, 2, 1, 1,
                                                     1, 1, 2, 1, 1, 1, 1, 0};

/// @brief Point where the contour crosses one side of a cell
///
/// The point is placed by linear interpolation between the two corners of the
/// side, where the value equals the level. Coordinates: x is the column and y
/// the row, as in the background image of the plot.
/// @param channel Image the cell belongs to
/// @param row,col Top left pixel of the cell
/// @param edge Side of the cell crossed by the contour
/// @param level Level of the contour
/// @return The (x, y) coordinates of the crossing point
template <std::floating_point T>
std::pair<double, double> EdgePoint(const Data<T, 2>& channel, std::size_t row,
                                    std::size_t col, Edge edge, double level) {
  // The two corners of the side, as (row, col)
  std::array<std::size_t, 2> start = {row, col};
  std::array<std::size_t, 2> end = {row, col + 1};
  switch (edge) {
    case Edge::kTop:
      break;
    case Edge::kRight:
      start = {row, col + 1};
      end = {row + 1, col + 1};
      break;
    case Edge::kBottom:
      start = {row + 1, col};
      end = {row + 1, col + 1};
      break;
    case Edge::kLeft:
      end = {row + 1, col};
      break;
  }
  const double start_value = channel(start);
  const double end_value = channel(end);
  // The side is crossed, so one corner is below the level and the other is
  // not: the two values differ and the division is safe
  const double t = (level - start_value) / (end_value - start_value);
  const double x = start[1] + t * (static_cast<double>(end[1]) - start[1]);
  const double y = start[0] + t * (static_cast<double>(end[0]) - start[0]);
  return {x, y};
}

/// @brief Finds the contour lines of an image at one level (marching squares)
///
/// Every cell of 2x2 neighbouring pixels gives 0, 1 or 2 segments. All the
/// segments are stored in one Series, separated by a NaN point so that
/// gnuplot does not join them.
/// @param channel Image to analyse
/// @param level Level of the contour
/// @return The segments: x0, y0, x1, y1, NaN, ... (empty if no contour)
template <std::floating_point T>
Series MarchingSquares(const Data<T, 2>& channel, double level) {
  const std::size_t rows = channel.shape()[0];
  const std::size_t cols = channel.shape()[1];
  constexpr double kGap = std::numeric_limits<double>::quiet_NaN();
  std::vector<double> x;
  std::vector<double> y;
  for (std::size_t row = 0; row + 1 < rows; ++row) {
    for (std::size_t col = 0; col + 1 < cols; ++col) {
      const double top_left = channel({row, col});
      const double top_right = channel({row, col + 1});
      const double bottom_right = channel({row + 1, col + 1});
      const double bottom_left = channel({row + 1, col});
      int cell_case =
          CellCase(top_left, top_right, bottom_right, bottom_left, level);

      // Cases 5 and 10 can be drawn in two ways. If the center of the cell
      // (mean of the corners) is above the level, the two corners above are
      // joined, which is drawn as the other ambiguous case.
      if (cell_case == 5 || cell_case == 10) {
        const double center =
            (top_left + top_right + bottom_right + bottom_left) / 4.0;
        if (center >= level) {
          cell_case = 15 - cell_case;
        }
      }

      for (int s = 0; s < kNumSegments[cell_case]; ++s) {
        const auto [first_edge, second_edge] = kCaseSegments[cell_case][s];
        const auto [x0, y0] = EdgePoint(channel, row, col, first_edge, level);
        const auto [x1, y1] = EdgePoint(channel, row, col, second_edge, level);
        x.insert(x.end(), {x0, x1, kGap});
        y.insert(y.end(), {y0, y1, kGap});
      }
    }
  }
  return Series(std::move(x), std::move(y));
}

/// @brief Chooses the level that best separates dark and bright pixels
/// (Otsu's method)
///
/// The values are put in a histogram (ComputeHistogram, histogram.h). Every
/// possible split after a bin k divides the bins into a dark class (bins 0 to
/// k) and a bright class (the others). For each split it computes
/// @f[
///   \sigma_B^2(k) = n_0 \, n_1 \, (\mu_0 - \mu_1)^2
/// @f]
/// where
/// - @f$ n_0 @f$, @f$ n_1 @f$ (dark_count, bright_count) are the numbers of
///   values in the dark and in the bright class;
/// - @f$ \mu_0 @f$, @f$ \mu_1 @f$ (dark_mean, bright_mean) are their means,
///   computed with the bin centers.
///
/// The split with the largest @f$ \sigma_B^2 @f$ is kept: the two classes are
/// then as far apart as possible, and (equivalently) the variance inside each
/// class is as small as possible. Otsu writes it with the fractions
/// @f$ w_i = n_i / n @f$; this only divides every value by @f$ n^2 @f$, so the
/// best split is the same.
/// @param values Pixel values
/// @param num_bins Number of bins of the histogram
/// @return The level at the split (between the two classes)
/// @throws std::invalid_argument If @p values is empty
template <std::floating_point T>
double OtsuLevel(std::span<const T> values, std::size_t num_bins = 256) {
  const Histogram histogram = ComputeHistogram(values, num_bins);
  if (histogram.width == 0.0) {
    return histogram.lowest;  // a single value: nothing to separate
  }

  // Total number of values and sum of the bin centers weighted by the counts
  double total = 0.0;
  double weighted_total = 0.0;
  for (std::size_t k = 0; k < num_bins; ++k) {
    const auto count = static_cast<double>(histogram.counts[k]);
    total += count;
    weighted_total += count * histogram.BinCenter(k);
  }

  // Bins 0..k form the dark class, the others the bright class
  double dark_count = 0.0;
  double dark_weighted = 0.0;
  double best_variance = -1.0;
  std::size_t best_split = 0;
  for (std::size_t k = 0; k + 1 < num_bins; ++k) {
    const auto count = static_cast<double>(histogram.counts[k]);
    dark_count += count;
    dark_weighted += count * histogram.BinCenter(k);
    const double bright_count = total - dark_count;
    if (dark_count == 0.0 || bright_count == 0.0) {
      continue;
    }
    const double dark_mean = dark_weighted / dark_count;
    const double bright_mean = (weighted_total - dark_weighted) / bright_count;
    const double variance = dark_count * bright_count *
                            (dark_mean - bright_mean) *
                            (dark_mean - bright_mean);
    if (variance > best_variance) {
      best_variance = variance;
      best_split = k;
    }
  }
  // Upper edge of the last dark bin
  return histogram.lowest +
         static_cast<double>(best_split + 1) * histogram.width;
}

}  // namespace internal

/// @brief Draws the contour lines of an image at one level, on the image
///
/// The level is either fixed or chosen from the image with Otsu's method. The
/// result of each channel is one Plot drawn with lines, with the channel as
/// background image. Only for images: it derives from Analysis<T, 2>, so it
/// cannot be built for a sound (compile error).
///
/// @tparam T Sample type of the analysed values (float or double)
template <std::floating_point T>
class ContourAnalysis final : public Analysis<T, 2> {
 public:
  /// @brief Creates a contour analysis
  /// @param level Level of the contours (not used if @p level_auto)
  /// @param level_auto If true, the level is chosen for each channel with
  /// Otsu's method
  /// @param labels Title and axis names of every plot. The level used is added
  /// at the end of the title.
  ContourAnalysis(double level, bool level_auto,
                  PlotLabels labels = {.title = "Contours",
                                       .x_label = "Column",
                                       .y_label = "Row"})
      : level_(level), level_auto_(level_auto), labels_(std::move(labels)) {}

 protected:
  /// @brief Computes the contours of one channel
  /// @param channel Image to analyse (read only and not copied)
  /// @return A Plot drawn with lines: one Series with all the segments (none
  /// if no contour) and a copy of the channel as background
  Plot ComputeChannel(const Data<T, 2>& channel) const override {
    double level = level_;
    if (level_auto_) {
      level = internal::OtsuLevel<T>(channel.values());
    }

    Plot plot;
    plot.labels = labels_;
    plot.labels.title += " (level " + FormatLevel(level) + ")";
    plot.style = PlotStyle::kLines;

    Series segments = internal::MarchingSquares(channel, level);
    if (!segments.x_values().empty()) {
      plot.series.push_back(std::move(segments));
    }

    // The Plot owns a copy of the image, converted to double
    Data<double, 2> background(channel.shape());
    std::copy(channel.begin(), channel.end(), background.begin());
    plot.background = std::move(background);
    return plot;
  }

 private:
  /// @brief Writes a level with 3 decimals, for the title
  /// @param level Level of the contours
  /// @return The level as text (ex: "0.250")
  static std::string FormatLevel(double level) {
    std::ostringstream text;
    text << std::fixed << std::setprecision(3) << level;
    return text.str();
  }

  double level_;       ///< Fixed level of the contours
  bool level_auto_;    ///< True if the level is chosen with Otsu's method
  PlotLabels labels_;  ///< Title and axis names of every plot
};

}  // namespace signal_processing

#endif  // PCSC_PROJECT_ANALYSIS_CONTOUR_ANALYSIS_H_
