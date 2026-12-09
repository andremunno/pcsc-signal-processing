/// @file
/// @brief Tests of ComputeHistogram and HistogramAnalysis

#include "analysis/histogram.h"

#include <gtest/gtest.h>

#include <numeric>
#include <span>
#include <stdexcept>
#include <vector>

#include "analysis/histogram_analysis.h"
#include "analysis/plot.h"
#include "data/image.h"
#include "data/sound.h"
#include "test_helpers.h"

namespace signal_processing {
namespace {

using test_helpers::MakeData1D;

constexpr double kTolerance = 1e-12;

// ---- ComputeHistogram -----------------------------------------------------

TEST(ComputeHistogramTest, CountsTheValuesInEqualBins) {
  // Range [0, 3], 4 bins of width 0.75
  const std::vector<double> values = {0, 0, 1, 1, 2, 3};
  const Histogram histogram = ComputeHistogram<double>(values, 4);
  EXPECT_DOUBLE_EQ(histogram.lowest, 0.0);
  EXPECT_DOUBLE_EQ(histogram.width, 0.75);
  EXPECT_EQ(histogram.counts, (std::vector<std::size_t>{2, 2, 1, 1}));
  EXPECT_DOUBLE_EQ(histogram.BinCenter(0), 0.375);
  EXPECT_DOUBLE_EQ(histogram.BinCenter(3), 2.625);
}

TEST(ComputeHistogramTest, LargestValueIsInTheLastBin) {
  const std::vector<double> values = {-1.0, 1.0};
  const Histogram histogram = ComputeHistogram<double>(values, 2);
  EXPECT_EQ(histogram.counts, (std::vector<std::size_t>{1, 1}));
}

TEST(ComputeHistogramTest, EqualValuesGiveZeroWidth) {
  const std::vector<double> values(5, 0.3);
  const Histogram histogram = ComputeHistogram<double>(values, 3);
  EXPECT_DOUBLE_EQ(histogram.width, 0.0);
  EXPECT_EQ(histogram.counts, (std::vector<std::size_t>{5, 0, 0}));
  EXPECT_DOUBLE_EQ(histogram.BinCenter(2), 0.3);
}

TEST(ComputeHistogramTest, RejectsNoValuesAndNoBins) {
  EXPECT_THROW(ComputeHistogram<double>(std::vector<double>{}, 4),
               std::invalid_argument);
  EXPECT_THROW(ComputeHistogram<double>(std::vector<double>{1.0}, 0),
               std::invalid_argument);
}

// ---- HistogramAnalysis ----------------------------------------------------

TEST(HistogramTest, CountsTheFractionOfValuesInEachBin) {
  // Range [0, 3] split into 4 bins of width 0.75:
  //   [0, 0.75): 0, 0   [0.75, 1.5): 1, 1   [1.5, 2.25): 2   [2.25, 3]: 3
  const Sound<double> sound({MakeData1D({0, 0, 1, 1, 2, 3})}, 8000);
  const HistogramAnalysis<double, 1> histogram(4);
  const std::vector<Plot> plots = histogram.Analyze(sound);
  ASSERT_EQ(plots.size(), 1u);
  ASSERT_EQ(plots[0].series.size(), 1u);
  const std::span<const double> x = plots[0].series[0].x_values();
  const std::span<const double> y = plots[0].series[0].y_values();
  const std::vector<double> centers = {0.375, 1.125, 1.875, 2.625};
  const std::vector<double> fractions = {2.0 / 6, 2.0 / 6, 1.0 / 6, 1.0 / 6};
  ASSERT_EQ(x.size(), 4u);
  for (std::size_t k = 0; k < 4; ++k) {
    EXPECT_NEAR(x[k], centers[k], kTolerance) << "bin " << k;
    EXPECT_NEAR(y[k], fractions[k], kTolerance) << "bin " << k;
  }
}

TEST(HistogramTest, FractionsSumToOne) {
  const Sound<double> sound(
      {MakeData1D({0.3, -1.2, 4.0, 2.2, 2.3, 0.0, 1.1, -0.5, 3.9})}, 8000);
  const std::vector<Plot> plots =
      HistogramAnalysis<double, 1>(5).Analyze(sound);
  const std::span<const double> y = plots[0].series[0].y_values();
  EXPECT_NEAR(std::accumulate(y.begin(), y.end(), 0.0), 1.0, kTolerance);
}

TEST(HistogramTest, ConstantChannelFallsInTheFirstBin) {
  const Sound<double> sound({MakeData1D({0.7, 0.7, 0.7})}, 8000);
  const std::vector<Plot> plots =
      HistogramAnalysis<double, 1>(3).Analyze(sound);
  const std::span<const double> y = plots[0].series[0].y_values();
  EXPECT_DOUBLE_EQ(y[0], 1.0);
  EXPECT_DOUBLE_EQ(y[1], 0.0);
}

TEST(HistogramTest, GivesOnePlotPerChannel) {
  const Image<double> image({Data<double, 2>({2, 2}), Data<double, 2>({2, 2})});
  EXPECT_EQ((HistogramAnalysis<double, 2>(4).Analyze(image).size()), 2u);
}

TEST(HistogramTest, RejectsZeroBins) {
  // Parentheses: the comma of the template would split the macro arguments
  EXPECT_THROW((HistogramAnalysis<double, 1>(0)), std::invalid_argument);
}

}  // namespace
}  // namespace signal_processing
