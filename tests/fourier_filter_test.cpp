/// @file
/// @brief Tests of FourierFilter on sounds and images whose spectrum is known

#include "processing/fourier_filter.h"

#include <gtest/gtest.h>

#include <cmath>
#include <cstddef>
#include <memory>
#include <numbers>
#include <stdexcept>
#include <vector>

#include "data/data.h"
#include "data/image.h"
#include "data/sound.h"
#include "processing/high_pass_mask.h"
#include "processing/low_pass_mask.h"
#include "test_helpers.h"

namespace signal_processing {
namespace {

constexpr double kTolerance = 1e-12;
constexpr double kPi = std::numbers::pi;

// cos(2 pi k j / n) for j = 0, ..., n - 1, times amplitude
std::vector<double> Cosine(std::size_t n, double k, double amplitude) {
  std::vector<double> values(n);
  for (std::size_t j = 0; j < n; ++j) {
    values[j] = amplitude * std::cos(2.0 * kPi * k * static_cast<double>(j) /
                                     static_cast<double>(n));
  }
  return values;
}

// Element-wise sum of the three vectors
std::vector<double> Sum(const std::vector<double>& a,
                        const std::vector<double>& b,
                        const std::vector<double>& c) {
  std::vector<double> result(a.size());
  for (std::size_t j = 0; j < a.size(); ++j) {
    result[j] = a[j] + b[j] + c[j];
  }
  return result;
}

void ExpectChannelNear(const Data<double, 1>& channel,
                       const std::vector<double>& expected) {
  ASSERT_EQ(channel.size(), expected.size());
  for (std::size_t j = 0; j < expected.size(); ++j) {
    EXPECT_NEAR(channel({j}), expected[j], kTolerance) << "j = " << j;
  }
}

// The signal of the course notes, n = 8: a constant, a slow wave (1
// oscillation, frequency 0.125) and a fast wave (3 oscillations, 0.375)
const std::vector<double> kConstant(8, 3.0);
const std::vector<double> kSlow = Cosine(8, 1.0, 2.0);
const std::vector<double> kFast = Cosine(8, 3.0, 1.0);

Sound<double> ThreeComponentSound() {
  return Sound<double>(
      {test_helpers::MakeData1D(Sum(kConstant, kSlow, kFast))}, 8000);
}

TEST(FourierFilterTest, LowPassRemovesTheFastWave) {
  Sound<double> sound = ThreeComponentSound();
  const FourierFilter<double, 1> filter(
      std::make_unique<LowPassMask<double>>(0.2));
  filter.Apply(sound);
  // 0 and 0.125 are kept, 0.375 is removed
  ExpectChannelNear(sound.channel(0),
                    Sum(kConstant, kSlow, std::vector<double>(8, 0.0)));
}

TEST(FourierFilterTest, HighPassKeepsOnlyTheFastWave) {
  Sound<double> sound = ThreeComponentSound();
  const FourierFilter<double, 1> filter(
      std::make_unique<HighPassMask<double>>(0.2));
  filter.Apply(sound);
  ExpectChannelNear(sound.channel(0), kFast);
}

TEST(FourierFilterTest, ChannelsAreFilteredIndependently) {
  // Left: slow wave only (kept). Right: fast wave only (removed).
  Sound<double> stereo({test_helpers::MakeData1D(kSlow),
                        test_helpers::MakeData1D(kFast)},
                       8000);
  const FourierFilter<double, 1> filter(
      std::make_unique<LowPassMask<double>>(0.2));
  filter.Apply(stereo);
  ExpectChannelNear(stereo.channel(0), kSlow);
  ExpectChannelNear(stereo.channel(1), std::vector<double>(8, 0.0));
}

TEST(FourierFilterTest, LowPassRemovesACheckerboardFromAnImage) {
  // 0.5 + 0.2 * (-1)^(row + col): the checkerboard has frequency 0.5 along
  // both axes, radial frequency sqrt(0.5) > 0.3, so only the mean is left
  Data<double, 2> channel({8, 8});
  for (std::size_t r = 0; r < 8; ++r) {
    for (std::size_t c = 0; c < 8; ++c) {
      channel({r, c}) = 0.5 + ((r + c) % 2 == 0 ? 0.2 : -0.2);
    }
  }
  Image<double> image({channel});
  const FourierFilter<double, 2> filter(
      std::make_unique<LowPassMask<double>>(0.3));
  filter.Apply(image);
  for (const double value : image.channel(0).values()) {
    EXPECT_NEAR(value, 0.5, kTolerance);
  }
}

TEST(FourierFilterTest, RejectsANullMask) {
  // Parentheses: the comma of the template would split the macro arguments
  EXPECT_THROW((FourierFilter<double, 1>(nullptr)), std::invalid_argument);
}

}  // namespace
}  // namespace signal_processing
