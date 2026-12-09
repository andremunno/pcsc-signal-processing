/// @file
/// @brief Tests of the contour computation: marching squares cases, segments,
/// Otsu's level and the ContourAnalysis plots

#include <gtest/gtest.h>

#include <cmath>
#include <cstddef>
#include <iomanip>
#include <span>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "analysis/contour_analysis.h"
#include "analysis/plot.h"
#include "data/image.h"
#include "test_helpers.h"

namespace signal_processing {
namespace {

using test_helpers::MakeData2D;

constexpr double kTolerance = 1e-12;

// ---- CellCase -------------------------------------------------------------

TEST(CellCaseTest, OneBitPerCornerAtOrAboveTheLevel) {
  // Bits: top left 1, top right 2, bottom right 4, bottom left 8
  EXPECT_EQ(internal::CellCase(0, 0, 0, 0, 0.5), 0);
  EXPECT_EQ(internal::CellCase(1, 0, 0, 0, 0.5), 1);
  EXPECT_EQ(internal::CellCase(0, 1, 0, 0, 0.5), 2);
  EXPECT_EQ(internal::CellCase(0, 0, 1, 0, 0.5), 4);
  EXPECT_EQ(internal::CellCase(0, 0, 0, 1, 0.5), 8);
  EXPECT_EQ(internal::CellCase(1, 0, 1, 0, 0.5), 5);
  EXPECT_EQ(internal::CellCase(1, 1, 1, 1, 0.5), 15);
  EXPECT_EQ(internal::CellCase(0.5, 0, 0, 0, 0.5), 1);  // equal counts as above
}

// ---- MarchingSquares --------------------------------------------------------

TEST(MarchingSquaresTest, NoContourWhenEverythingIsBelow) {
  const Series segments =
      internal::MarchingSquares(MakeData2D(2, 2, {0, 0, 0, 0}), 0.5);
  EXPECT_TRUE(segments.x_values().empty());
}

TEST(MarchingSquaresTest, EveryCaseGivesItsNumberOfSegments) {
  // All 16 cells of corners 0 or 1, level 0.5: no segment for cases 0 and 15,
  // two for the saddles 5 and 10, one for the others
  for (int cell_case = 0; cell_case < 16; ++cell_case) {
    const double top_left = cell_case & 1;
    const double top_right = (cell_case >> 1) & 1;
    const double bottom_right = (cell_case >> 2) & 1;
    const double bottom_left = (cell_case >> 3) & 1;
    ASSERT_EQ(
        internal::CellCase(top_left, top_right, bottom_right, bottom_left, 0.5),
        cell_case);
    std::size_t expected_segments = 1;
    if (cell_case == 0 || cell_case == 15) {
      expected_segments = 0;
    } else if (cell_case == 5 || cell_case == 10) {
      expected_segments = 2;
    }
    const Series segments = internal::MarchingSquares(
        MakeData2D(2, 2, {top_left, top_right, bottom_left, bottom_right}),
        0.5);
    // Each segment is two points followed by a NaN separator
    EXPECT_EQ(segments.x_values().size(), 3 * expected_segments)
        << "case " << cell_case;
  }
}

TEST(MarchingSquaresTest, VerticalEdgeGivesOneInterpolatedSegment) {
  // 0 1      Left column below, right column above: case 6, one segment
  // 0 1      from the middle of the top side to the middle of the bottom side
  const Series segments =
      internal::MarchingSquares(MakeData2D(2, 2, {0, 1, 0, 1}), 0.5);
  const std::span<const double> x = segments.x_values();
  const std::span<const double> y = segments.y_values();
  ASSERT_EQ(x.size(), 3u);  // two points, then the NaN separator
  EXPECT_NEAR(x[0], 0.5, kTolerance);
  EXPECT_NEAR(y[0], 0.0, kTolerance);
  EXPECT_NEAR(x[1], 0.5, kTolerance);
  EXPECT_NEAR(y[1], 1.0, kTolerance);
  EXPECT_TRUE(std::isnan(x[2]));
  EXPECT_TRUE(std::isnan(y[2]));
}

TEST(MarchingSquaresTest, CrossingPointIsInterpolatedLinearly) {
  // Top side from 0 to 1: the level 0.25 is crossed at a quarter of the side
  const Series segments =
      internal::MarchingSquares(MakeData2D(2, 2, {0, 1, 0, 1}), 0.25);
  EXPECT_NEAR(segments.x_values()[0], 0.25, kTolerance);
}

TEST(MarchingSquaresTest, SaddleWithTheCenterBelowSeparatesTheBrightCorners) {
  // 1 0      Case 5. The center (mean 0.5) is below 0.6: the two bright corners
  // 0 1      are cut off separately; the first segment goes from the left side
  //          to the top side, around the top left corner
  const Series segments =
      internal::MarchingSquares(MakeData2D(2, 2, {1, 0, 0, 1}), 0.6);
  const std::span<const double> x = segments.x_values();
  const std::span<const double> y = segments.y_values();
  ASSERT_EQ(x.size(), 6u);  // two segments
  EXPECT_NEAR(x[0], 0.0, kTolerance);
  EXPECT_NEAR(y[0], 0.4, kTolerance);
  EXPECT_NEAR(x[1], 0.4, kTolerance);
  EXPECT_NEAR(y[1], 0.0, kTolerance);
}

TEST(MarchingSquaresTest, SaddleWithTheCenterAboveJoinsTheBrightCorners) {
  // Same cell, level 0.5: the center is at the level, so the bright corners
  // are joined and the dark ones cut off (drawn as case 10); the first
  // segment goes from the top side to the right side
  const Series segments =
      internal::MarchingSquares(MakeData2D(2, 2, {1, 0, 0, 1}), 0.5);
  const std::span<const double> x = segments.x_values();
  const std::span<const double> y = segments.y_values();
  ASSERT_EQ(x.size(), 6u);
  EXPECT_NEAR(x[0], 0.5, kTolerance);
  EXPECT_NEAR(y[0], 0.0, kTolerance);
  EXPECT_NEAR(x[1], 1.0, kTolerance);
  EXPECT_NEAR(y[1], 0.5, kTolerance);
}

TEST(MarchingSquaresTest, BrightPixelIsSurroundedByAClosedDiamond) {
  // A single bright pixel at (1, 1): four cells, one segment each, and every
  // point is half way between the pixel and a neighbour
  const Series segments = internal::MarchingSquares(
      MakeData2D(3, 3, {0, 0, 0, 0, 1, 0, 0, 0, 0}), 0.5);
  const std::span<const double> x = segments.x_values();
  const std::span<const double> y = segments.y_values();
  ASSERT_EQ(x.size(), 4u * 3u);
  for (std::size_t i = 0; i < x.size(); ++i) {
    if (i % 3 == 2) {
      continue;  // separator
    }
    EXPECT_NEAR(std::abs(x[i] - 1.0) + std::abs(y[i] - 1.0), 0.5, kTolerance);
  }
}

// ---- OtsuLevel ------------------------------------------------------------

TEST(OtsuLevelTest, SplitsTwoGroupsOfValues) {
  std::vector<double> values;
  for (int i = 0; i < 50; ++i) {
    values.push_back(0.1 + 0.001 * i);  // dark group around 0.1
    values.push_back(0.8 + 0.001 * i);  // bright group around 0.8
  }
  // Every dark value is below the level, every bright value at or above it
  const double level = internal::OtsuLevel<double>(values);
  EXPECT_GT(level, 0.149);
  EXPECT_LE(level, 0.8);
}

TEST(OtsuLevelTest, ConstantValuesGiveThatValue) {
  const std::vector<double> values(10, 0.42);
  EXPECT_DOUBLE_EQ(internal::OtsuLevel<double>(values), 0.42);
}

TEST(OtsuLevelTest, RejectsNoValues) {
  EXPECT_THROW(internal::OtsuLevel<double>(std::vector<double>{}),
               std::invalid_argument);
}

// ---- ContourAnalysis --------------------------------------------------------

TEST(ContourAnalysisTest, GivesALinePlotOnACopyOfTheImage) {
  const Data<double, 2> channel = MakeData2D(3, 3, {0, 0, 0, 0, 1, 0, 0, 0, 0});
  const Image<double> image({channel});
  const ContourAnalysis<double> analysis(0.5, false);
  const std::vector<Plot> plots = analysis.Analyze(image);
  ASSERT_EQ(plots.size(), 1u);
  EXPECT_EQ(plots[0].style, PlotStyle::kLines);
  EXPECT_EQ(plots[0].series.size(), 1u);
  EXPECT_NE(plots[0].labels.title.find("(level 0.500)"), std::string::npos);
  ASSERT_TRUE(plots[0].background.has_value());
  for (std::size_t i = 0; i < channel.size(); ++i) {
    EXPECT_EQ(plots[0].background->values()[i], channel.values()[i]);
  }
}

TEST(ContourAnalysisTest, NoSeriesWhenThereIsNoContour) {
  const Image<double> image({MakeData2D(2, 2, {0, 0, 0, 0})});
  const std::vector<Plot> plots =
      ContourAnalysis<double>(0.5, false).Analyze(image);
  EXPECT_TRUE(plots[0].series.empty());
  EXPECT_TRUE(plots[0].background.has_value());
}

TEST(ContourAnalysisTest, AutomaticLevelUsesOtsu) {
  const Data<double, 2> channel =
      MakeData2D(2, 3, {0.1, 0.1, 0.9, 0.1, 0.9, 0.9});
  const std::vector<Plot> plots =
      ContourAnalysis<double>(0.0, true).Analyze(Image<double>({channel}));
  const double otsu = internal::OtsuLevel<double>(channel.values());
  std::ostringstream expected;
  expected << std::fixed << std::setprecision(3) << otsu;
  EXPECT_NE(plots[0].labels.title.find("(level " + expected.str() + ")"),
            std::string::npos);
}

}  // namespace
}  // namespace signal_processing
