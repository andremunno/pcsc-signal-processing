/// @file
/// @brief Tests of the FFT: known spectra, agreement with the definition of
/// the DFT, and forward-inverse round trips (1D, 2D, 3D)

#include "processing/fft.h"

#include <gtest/gtest.h>

#include <cmath>
#include <complex>
#include <cstddef>
#include <numbers>
#include <span>
#include <vector>

#include "data/data.h"

namespace signal_processing {
namespace {

using Complex = std::complex<double>;

constexpr double kTolerance = 1e-10;
constexpr double kPi = std::numbers::pi;

// Checks that two complex sequences are equal up to kTolerance
void ExpectNear(std::span<const Complex> actual,
                std::span<const Complex> expected) {
  ASSERT_EQ(actual.size(), expected.size());
  for (std::size_t k = 0; k < actual.size(); ++k) {
    EXPECT_NEAR(actual[k].real(), expected[k].real(), kTolerance)
        << "index " << k;
    EXPECT_NEAR(actual[k].imag(), expected[k].imag(), kTolerance)
        << "index " << k;
  }
}

// Some values with no particular structure, the same at every call
std::vector<Complex> SampleValues(std::size_t n) {
  std::vector<Complex> values(n);
  for (std::size_t j = 0; j < n; ++j) {
    const double x = static_cast<double>(j);
    values[j] = {std::sin(0.7 * x) + 0.3 * std::cos(1.3 * x),
                 0.5 * std::cos(0.4 * x * x)};
  }
  return values;
}

// The DFT computed from its definition, written again here (not taken from
// fft.h) so that the FFT is compared with an independent computation:
// X_k = sum_j x_j exp(-2 pi i j k / n)
std::vector<Complex> DefinitionDft(const std::vector<Complex>& x) {
  const std::size_t n = x.size();
  std::vector<Complex> result(n);
  for (std::size_t k = 0; k < n; ++k) {
    for (std::size_t j = 0; j < n; ++j) {
      const double angle = -2.0 * kPi * static_cast<double>(j * k) /
                           static_cast<double>(n);
      result[k] += x[j] * std::polar(1.0, angle);
    }
  }
  return result;
}

// ---- Known spectra (n = 8) ----------------------------------------------

TEST(FftTest, ImpulseGivesAFlatSpectrum) {
  // x = [1, 0, ..., 0]: only j = 0 contributes, and exp(0) = 1 for every k
  std::vector<Complex> x(8);
  x[0] = 1.0;
  fft::Forward1D<double>(x);
  ExpectNear(x, std::vector<Complex>(8, 1.0));
}

TEST(FftTest, ConstantGivesOnlyTheZeroFrequency) {
  // x_j = 2.5: X_0 = 8 * 2.5, and the other waves sum to zero
  std::vector<Complex> x(8, 2.5);
  fft::Forward1D<double>(x);
  std::vector<Complex> expected(8);
  expected[0] = 20.0;
  ExpectNear(x, expected);
}

TEST(FftTest, CosineGivesTwoPeaks) {
  // cos(2 pi j / 8) = (e^{+} + e^{-}) / 2: half of the energy in bin 1, half
  // in bin 7 (the negative frequency -1/8), each equal to n / 2 = 4
  std::vector<Complex> x(8);
  for (std::size_t j = 0; j < 8; ++j) {
    x[j] = std::cos(2.0 * kPi * static_cast<double>(j) / 8.0);
  }
  fft::Forward1D<double>(x);
  std::vector<Complex> expected(8);
  expected[1] = 4.0;
  expected[7] = 4.0;
  ExpectNear(x, expected);
}

// ---- Agreement with the definition ---------------------------------------

TEST(FftTest, MatchesTheDefinitionForAPowerOfTwo) {
  std::vector<Complex> x = SampleValues(16);  // radix-2 down to size 1
  const std::vector<Complex> expected = DefinitionDft(x);
  fft::Forward1D<double>(x);
  ExpectNear(x, expected);
}

TEST(FftTest, MatchesTheDefinitionForAMixedSize) {
  std::vector<Complex> x = SampleValues(12);  // 12 = 4 * 3: radix-2, then DFT
  const std::vector<Complex> expected = DefinitionDft(x);
  fft::Forward1D<double>(x);
  ExpectNear(x, expected);
}

TEST(FftTest, MatchesTheDefinitionForAPrimeSize) {
  std::vector<Complex> x = SampleValues(7);  // odd: direct DFT only
  const std::vector<Complex> expected = DefinitionDft(x);
  fft::Forward1D<double>(x);
  ExpectNear(x, expected);
}

TEST(FftTest, TwoDimensionalTransformMatchesTheDefinition) {
  // X(k0, k1) = sum over (j0, j1) of x(j0, j1) exp(-2 pi i (j0 k0 / n0 +
  // j1 k1 / n1)), computed directly for a 3 x 4 array
  const std::size_t n0 = 3;
  const std::size_t n1 = 4;
  const std::vector<Complex> values = SampleValues(n0 * n1);
  Data<Complex, 2> data({n0, n1});
  std::copy(values.begin(), values.end(), data.begin());

  Data<Complex, 2> expected({n0, n1});
  for (std::size_t k0 = 0; k0 < n0; ++k0) {
    for (std::size_t k1 = 0; k1 < n1; ++k1) {
      for (std::size_t j0 = 0; j0 < n0; ++j0) {
        for (std::size_t j1 = 0; j1 < n1; ++j1) {
          const double phase =
              static_cast<double>(j0 * k0) / static_cast<double>(n0) +
              static_cast<double>(j1 * k1) / static_cast<double>(n1);
          expected({k0, k1}) +=
              data({j0, j1}) * std::polar(1.0, -2.0 * kPi * phase);
        }
      }
    }
  }
  fft::Forward(data);
  ExpectNear(data.values(), expected.values());
}

// ---- Round trips: Inverse(Forward(x)) == x -------------------------------

TEST(FftTest, RoundTripForSeveralSizes) {
  for (const std::size_t n : {1u, 2u, 6u, 7u, 8u, 12u, 64u}) {
    SCOPED_TRACE("n = " + std::to_string(n));
    const std::vector<Complex> original = SampleValues(n);
    std::vector<Complex> x = original;
    fft::Forward1D<double>(x);
    fft::Inverse1D<double>(x);
    ExpectNear(x, original);
  }
}

TEST(FftTest, RoundTripIn3D) {
  const std::vector<Complex> values = SampleValues(3 * 4 * 5);
  Data<Complex, 3> data({3, 4, 5});
  std::copy(values.begin(), values.end(), data.begin());
  fft::Forward(data);
  fft::Inverse(data);
  ExpectNear(data.values(), values);
}

}  // namespace
}  // namespace signal_processing
