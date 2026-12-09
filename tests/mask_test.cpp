/// @file
/// @brief Tests of the ideal low-pass and high-pass masks

#include <gtest/gtest.h>

#include <limits>
#include <stdexcept>

#include "processing/high_pass_mask.h"
#include "processing/low_pass_mask.h"

namespace signal_processing {
namespace {

TEST(LowPassMaskTest, KeepsTheFrequenciesUpToTheCutoff) {
  const LowPassMask<double> mask(0.2);
  EXPECT_EQ(mask.Gain(0.0), 1.0);
  EXPECT_EQ(mask.Gain(0.1), 1.0);
  EXPECT_EQ(mask.Gain(0.2), 1.0);  // the cutoff itself is kept
  EXPECT_EQ(mask.Gain(0.3), 0.0);
  EXPECT_EQ(mask.Gain(0.5), 0.0);
}

TEST(HighPassMaskTest, KeepsTheFrequenciesFromTheCutoff) {
  const HighPassMask<double> mask(0.2);
  EXPECT_EQ(mask.Gain(0.0), 0.0);
  EXPECT_EQ(mask.Gain(0.1), 0.0);
  EXPECT_EQ(mask.Gain(0.2), 1.0);  // the cutoff itself is kept
  EXPECT_EQ(mask.Gain(0.3), 1.0);
}

TEST(MaskTest, LowPassAndHighPassAreComplementaryAwayFromTheCutoff) {
  const LowPassMask<double> low(0.2);
  const HighPassMask<double> high(0.2);
  for (const double f : {0.0, 0.05, 0.15, 0.25, 0.4, 0.5}) {
    EXPECT_EQ(low.Gain(f) + high.Gain(f), 1.0) << "f = " << f;
  }
}

TEST(MaskTest, BothMasksKeepTheirCutoff) {
  // The cutoff is stored once, in CutoffMask, for both masks
  EXPECT_DOUBLE_EQ(LowPassMask<double>(0.2).cutoff(), 0.2);
  EXPECT_DOUBLE_EQ(HighPassMask<double>(0.05).cutoff(), 0.05);
}

TEST(MaskTest, RejectsANonPositiveOrNonFiniteCutoff) {
  constexpr double kNan = std::numeric_limits<double>::quiet_NaN();
  constexpr double kInfinity = std::numeric_limits<double>::infinity();
  for (const double cutoff : {0.0, -0.1, kNan, kInfinity}) {
    EXPECT_THROW(LowPassMask<double>{cutoff}, std::invalid_argument)
        << "cutoff = " << cutoff;
    EXPECT_THROW(HighPassMask<double>{cutoff}, std::invalid_argument)
        << "cutoff = " << cutoff;
  }
}

}  // namespace
}  // namespace signal_processing
