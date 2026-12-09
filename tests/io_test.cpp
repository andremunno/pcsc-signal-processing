/// @file
/// @brief Tests of the PGM and WAV readers and writers: round trips through a
/// file, the out of range policies, and invalid files

#include <gtest/gtest.h>

#include <cmath>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <numbers>
#include <stdexcept>
#include <vector>

#include "data/image.h"
#include "data/sound.h"
#include "io/pgm_reader.h"
#include "io/pgm_writer.h"
#include "io/wav_reader.h"
#include "io/wav_writer.h"
#include "test_helpers.h"

namespace signal_processing {
namespace {

using test_helpers::MakeData1D;
using test_helpers::MakeData2D;
using test_helpers::TempFile;

// Writes text to a file (to build small or broken files by hand)
void WriteText(const std::filesystem::path& path, const std::string& text) {
  std::ofstream file(path, std::ios::binary);
  file << text;
}

// ---- PGM ------------------------------------------------------------------

TEST(PgmTest, EightBitRoundTrip) {
  // Gray levels k / 255 are written exactly and read back exactly
  const Image<double> image({MakeData2D(
      2, 3, {0.0, 1.0 / 255, 0.5 - 0.5 / 255, 128.0 / 255, 254.0 / 255, 1.0})});
  const std::filesystem::path path = TempFile("round_trip_8bit.pgm");
  PgmWriter<double>(OutOfRangePolicy::kClamp, 255).Write(image, path);

  const Image<double> read = PgmReader<double>().Read(path);
  ASSERT_EQ(read.num_channels(), 1u);
  ASSERT_EQ(read.channel(0).shape(), image.channel(0).shape());
  for (std::size_t i = 0; i < 6; ++i) {
    EXPECT_NEAR(read.channel(0).values()[i], image.channel(0).values()[i],
                1e-12);
  }
  EXPECT_EQ(ReadPgmMaxValue(path), 255);
}

TEST(PgmTest, SixteenBitRoundTrip) {
  // max_value >= 256: two bytes per pixel, most significant first
  const Image<double> image(
      {MakeData2D(1, 4, {0.0, 1.0 / 65535, 40000.0 / 65535, 1.0})});
  const std::filesystem::path path = TempFile("round_trip_16bit.pgm");
  PgmWriter<double>(OutOfRangePolicy::kClamp, 65535).Write(image, path);

  const Image<double> read = PgmReader<double>().Read(path);
  for (std::size_t i = 0; i < 4; ++i) {
    EXPECT_NEAR(read.channel(0).values()[i], image.channel(0).values()[i],
                1e-12);
  }
  EXPECT_EQ(ReadPgmMaxValue(path), 65535);
}

TEST(PgmTest, ClampPolicyClipsToBlackAndWhite) {
  const Image<double> image({MakeData2D(1, 3, {-0.3, 0.5, 1.7})});
  const std::filesystem::path path = TempFile("clamp.pgm");
  PgmWriter<double>(OutOfRangePolicy::kClamp, 255).Write(image, path);
  const Image<double> read = PgmReader<double>().Read(path);
  EXPECT_DOUBLE_EQ(read.channel(0)({0, 0}), 0.0);
  EXPECT_DOUBLE_EQ(read.channel(0)({0, 2}), 1.0);
}

TEST(PgmTest, RescalePolicyStretchesToTheFullRange) {
  // 2, 4, 6 become 0, 0.5, 1 (0.5 is quantized to 128 / 255)
  const Image<double> image({MakeData2D(1, 3, {2.0, 4.0, 6.0})});
  const std::filesystem::path path = TempFile("rescale.pgm");
  PgmWriter<double>(OutOfRangePolicy::kRescale, 255).Write(image, path);
  const Image<double> read = PgmReader<double>().Read(path);
  EXPECT_DOUBLE_EQ(read.channel(0)({0, 0}), 0.0);
  EXPECT_NEAR(read.channel(0)({0, 1}), 0.5, 1.0 / 255);
  EXPECT_DOUBLE_EQ(read.channel(0)({0, 2}), 1.0);
}

TEST(PgmTest, ReadsAsciiFilesWithComments) {
  const std::filesystem::path path = TempFile("ascii.pgm");
  WriteText(path, "P2\n# a comment\n3 2\n4\n0 1 2\n3 4 0\n");
  const Image<double> read = PgmReader<double>().Read(path);
  ASSERT_EQ(read.channel(0).shape()[0], 2u);       // rows
  ASSERT_EQ(read.channel(0).shape()[1], 3u);       // columns
  EXPECT_DOUBLE_EQ(read.channel(0)({0, 2}), 0.5);  // 2 / 4
  EXPECT_DOUBLE_EQ(read.channel(0)({1, 1}), 1.0);  // 4 / 4
}

TEST(PgmTest, RejectsMissingAndInvalidFiles) {
  EXPECT_THROW(PgmReader<double>().Read(TempFile("does_not_exist.pgm")),
               std::runtime_error);

  const std::filesystem::path color = TempFile("color.ppm");
  WriteText(color, "P3\n1 1\n255\n0 0 0\n");  // a color image, not a PGM
  EXPECT_THROW(PgmReader<double>().Read(color), std::runtime_error);

  const std::filesystem::path truncated = TempFile("truncated.pgm");
  WriteText(truncated, "P5\n4 4\n255\nab");  // 2 bytes instead of 16
  EXPECT_THROW(PgmReader<double>().Read(truncated), std::runtime_error);
}

// ---- WAV ------------------------------------------------------------------

std::vector<double> Sine(std::size_t n, double frequency, double amplitude) {
  std::vector<double> values(n);
  for (std::size_t j = 0; j < n; ++j) {
    values[j] = amplitude * std::sin(2.0 * std::numbers::pi * frequency *
                                     static_cast<double>(j));
  }
  return values;
}

TEST(WavTest, StereoSixteenBitRoundTrip) {
  const Sound<double> sound(
      {MakeData1D(Sine(100, 0.01, 0.8)), MakeData1D(Sine(100, 0.05, -0.3))},
      16000);
  const std::filesystem::path path = TempFile("stereo.wav");
  WavWriter<double>(OutOfRangePolicy::kClamp, 16).Write(sound, path);

  const Sound<double> read = WavReader<double>().Read(path);
  EXPECT_EQ(read.sample_rate(), 16000);
  ASSERT_EQ(read.num_channels(), 2u);
  ASSERT_EQ(read.channel(0).size(), 100u);
  // 16 bits: the error is at most about one quantization step, 1 / 32767
  for (std::size_t c = 0; c < 2; ++c) {
    for (std::size_t j = 0; j < 100; ++j) {
      EXPECT_NEAR(read.channel(c)({j}), sound.channel(c)({j}), 2.0 / 32767);
    }
  }
}

TEST(WavTest, MoreBitsGiveASmallerError) {
  const Sound<double> sound({MakeData1D(Sine(50, 0.02, 0.9))}, 8000);
  const std::filesystem::path path = TempFile("mono24.wav");
  WavWriter<double>(OutOfRangePolicy::kClamp, 24).Write(sound, path);
  const Sound<double> read = WavReader<double>().Read(path);
  for (std::size_t j = 0; j < 50; ++j) {
    EXPECT_NEAR(read.channel(0)({j}), sound.channel(0)({j}), 1e-6);
  }
}

TEST(WavTest, FullScaleFloatKeepsItsSignIn32Bits) {
  // In float, 1.0 * (2^31 - 1) rounds to 2^31, which does not fit in 32 bits
  Data<float, 1> samples({2});
  samples({0}) = 1.0F;
  samples({1}) = -1.0F;
  const Sound<float> sound({samples}, 8000);
  const std::filesystem::path path = TempFile("full_scale32.wav");
  WavWriter<float>(OutOfRangePolicy::kClamp, 32).Write(sound, path);
  const Sound<float> read = WavReader<float>().Read(path);
  EXPECT_NEAR(read.channel(0)({0}), 1.0F, 1e-6);
  EXPECT_NEAR(read.channel(0)({1}), -1.0F, 1e-6);
}

TEST(WavTest, RescalePolicyDividesByThePeak) {
  // Peak 4: 0, 2, -4 become 0, 0.5, -1
  const Sound<double> sound({MakeData1D({0.0, 2.0, -4.0})}, 8000);
  const std::filesystem::path path = TempFile("rescale.wav");
  WavWriter<double>(OutOfRangePolicy::kRescale, 16).Write(sound, path);
  const Sound<double> read = WavReader<double>().Read(path);
  EXPECT_NEAR(read.channel(0)({0}), 0.0, 1e-4);
  EXPECT_NEAR(read.channel(0)({1}), 0.5, 1e-4);
  EXPECT_NEAR(read.channel(0)({2}), -1.0, 1e-4);
}

TEST(WavTest, RejectsAnUnsupportedSampleSize) {
  EXPECT_THROW(WavWriter<double>(OutOfRangePolicy::kClamp, 8),
               std::invalid_argument);
}

TEST(WavTest, RejectsAMissingFile) {
  EXPECT_THROW(WavReader<double>().Read(TempFile("does_not_exist.wav")),
               std::runtime_error);
}

}  // namespace
}  // namespace signal_processing
