/// @file
/// @brief Tests of Spectrum (bin frequencies, magnitude, phase, scaling) and
/// of the conversions between a real channel and its spectrum

#include "data/spectrum.h"

#include <gtest/gtest.h>

#include <cmath>
#include <complex>
#include <cstddef>
#include <vector>

#include "data/data.h"
#include "processing/spectrum_conversion.h"
#include "test_helpers.h"

namespace signal_processing {
namespace {

using Complex = std::complex<double>;
using test_helpers::MakeData1D;

constexpr double kTolerance = 1e-12;

// Spectrum of shape {n} whose coefficients are all equal to value
Spectrum<double, 1> UniformSpectrum(std::size_t n, Complex value) {
  Data<Complex, 1> data({n});
  std::fill(data.begin(), data.end(), value);
  return Spectrum<double, 1>(std::move(data));
}

TEST(SpectrumTest, BinFrequenciesForAnEvenLength) {
  // Bin k is the wave with k oscillations along the n samples: k / n, and
  // (k - n) / n past the middle (negative frequencies)
  const Spectrum<double, 1> spectrum = UniformSpectrum(8, 0.0);
  const std::vector<double> expected = {0.0,    0.125, 0.25,  0.375,
                                        0.5,    -0.375, -0.25, -0.125};
  for (std::size_t k = 0; k < 8; ++k) {
    EXPECT_DOUBLE_EQ(spectrum.BinFrequency(0, k), expected[k]) << "k = " << k;
  }
}

TEST(SpectrumTest, BinFrequenciesForAnOddLength) {
  const Spectrum<double, 1> spectrum = UniformSpectrum(5, 0.0);
  const std::vector<double> expected = {0.0, 0.2, 0.4, -0.4, -0.2};
  for (std::size_t k = 0; k < 5; ++k) {
    EXPECT_DOUBLE_EQ(spectrum.BinFrequency(0, k), expected[k]) << "k = " << k;
  }
}

TEST(SpectrumTest, BinFrequenciesDependOnlyOnTheLength) {
  const Spectrum<double, 1> zeros = UniformSpectrum(8, 0.0);
  const Spectrum<double, 1> others = UniformSpectrum(8, {3.0, -1.0});
  for (std::size_t k = 0; k < 8; ++k) {
    EXPECT_EQ(zeros.BinFrequency(0, k), others.BinFrequency(0, k));
  }
}

TEST(SpectrumTest, RadialFrequencyCombinesTheAxes) {
  // 4 x 4: the bin frequencies of each axis are 0, 0.25, 0.5, -0.25
  const Spectrum<double, 2> spectrum(Data<Complex, 2>({4, 4}));
  const Data<double, 2> radial = spectrum.RadialFrequencies();
  EXPECT_DOUBLE_EQ(radial({0, 0}), 0.0);
  EXPECT_DOUBLE_EQ(radial({0, 1}), 0.25);
  EXPECT_DOUBLE_EQ(radial({3, 0}), 0.25);  // |-0.25|
  EXPECT_DOUBLE_EQ(radial({1, 1}), std::sqrt(0.25 * 0.25 + 0.25 * 0.25));
  EXPECT_DOUBLE_EQ(radial({2, 2}), std::sqrt(0.5));
}

TEST(SpectrumTest, MagnitudeAndPhase) {
  const Spectrum<double, 1> spectrum = UniformSpectrum(3, {3.0, 4.0});
  EXPECT_DOUBLE_EQ(spectrum.Magnitude()({0}), 5.0);
  EXPECT_DOUBLE_EQ(spectrum.Phase()({2}), std::atan2(4.0, 3.0));
}

TEST(SpectrumTest, ScaleMultipliesEachCoefficientByItsGain) {
  Spectrum<double, 1> spectrum = UniformSpectrum(3, {1.0, 2.0});
  spectrum.Scale(MakeData1D({0.0, 1.0, 2.0}));
  const Data<Complex, 1> data = spectrum.TakeData();
  EXPECT_EQ(data({0}), Complex(0.0, 0.0));
  EXPECT_EQ(data({1}), Complex(1.0, 2.0));
  EXPECT_EQ(data({2}), Complex(2.0, 4.0));
}

TEST(SpectrumConversionTest, RealChannelRoundTrip) {
  const Data<double, 1> channel = MakeData1D({0.5, -1.0, 2.0, 0.0, 3.5, 1.25});
  const Data<double, 1> back = FromSpectrum(ToSpectrum(channel));
  ASSERT_EQ(back.size(), channel.size());
  for (std::size_t k = 0; k < channel.size(); ++k) {
    EXPECT_NEAR(back({k}), channel({k}), kTolerance);
  }
}

TEST(SpectrumConversionTest, SpectrumOfARealChannelIsHermitian) {
  // For a real signal X_{n-k} is the complex conjugate of X_k
  const Data<double, 1> channel = MakeData1D({0.5, -1.0, 2.0, 0.0, 3.5, 1.25});
  Spectrum<double, 1> spectrum = ToSpectrum(channel);
  const Data<Complex, 1> data = spectrum.TakeData();
  const std::size_t n = data.size();
  for (std::size_t k = 1; k < n; ++k) {
    EXPECT_NEAR(data({n - k}).real(), data({k}).real(), kTolerance);
    EXPECT_NEAR(data({n - k}).imag(), -data({k}).imag(), kTolerance);
  }
}

}  // namespace
}  // namespace signal_processing
