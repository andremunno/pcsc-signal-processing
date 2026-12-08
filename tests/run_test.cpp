/// @file
/// @brief End-to-end tests of Run: a real configuration, real files, and the
/// errors reported before any file is read
///
/// Inside a TEST, Run is written signal_processing::Run: every test is a class
/// derived from ::testing::Test, which has its own (private) Run() method that
/// would hide ours.

#include "orchestration/run.h"

#include <gtest/gtest.h>

#include <cmath>
#include <cstddef>
#include <filesystem>
#include <numbers>
#include <stdexcept>
#include <vector>

#include "data/image.h"
#include "data/sound.h"
#include "io/pgm_reader.h"
#include "io/pgm_writer.h"
#include "io/wav_reader.h"
#include "io/wav_writer.h"
#include "orchestration/config.h"
#include "test_helpers.h"

namespace signal_processing {
namespace {

using test_helpers::MakeData1D;
using test_helpers::MakeData2D;
using test_helpers::TempFile;

Config LowPassConfig(const std::filesystem::path& input,
                     const std::filesystem::path& output) {
  Config config;
  config.input = input;
  config.output = output;
  config.filters.push_back({.type = "lowpass", .cutoff = 0.3});
  return config;
}

TEST(RunTest, FiltersAnImageFromFileToFile) {
  // Checkerboard around 0.5: the low-pass leaves a uniform gray
  const std::filesystem::path input = TempFile("run_input.pgm");
  PgmWriter<double>().Write(
      Image<double>({MakeData2D(2, 4, {0.7, 0.3, 0.7, 0.3,
                                       0.3, 0.7, 0.3, 0.7})}),
      input);
  const std::filesystem::path output = TempFile("run_dir") / "result.pgm";
  std::filesystem::remove_all(output.parent_path());

  signal_processing::Run(LowPassConfig(input, output));

  ASSERT_TRUE(std::filesystem::exists(output));  // directory created too
  const Image<double> result = PgmReader<double>().Read(output);
  ASSERT_EQ(result.channel(0).shape()[0], 2u);
  ASSERT_EQ(result.channel(0).shape()[1], 4u);
  for (const double value : result.channel(0).values()) {
    EXPECT_NEAR(value, 0.5, 1.0 / 255);
  }
}

TEST(RunTest, AutomaticMaxValueKeepsTheDepthOfTheInput) {
  // An input with max value 4095 (2 bytes per pixel) gives an output with the
  // same max value, instead of the default 255
  const std::filesystem::path input = TempFile("run_input_12bit.pgm");
  PgmWriter<double>(OutOfRangePolicy::kClamp, 4095)
      .Write(Image<double>({MakeData2D(2, 2, {0.1, 0.2, 0.3, 0.4})}), input);
  const std::filesystem::path output = TempFile("run_output_12bit.pgm");
  Config config = LowPassConfig(input, output);
  config.max_value_auto = true;

  signal_processing::Run(config);

  EXPECT_EQ(ReadPgmMaxValue(output), 4095);
}

TEST(RunTest, FiltersAStereoSoundFromFileToFile) {
  // Left: slow wave (frequency 4 / 256, kept). Right: the same plus a fast
  // wave (0.375, removed by the cutoff 0.3). After the low-pass both channels
  // are the slow wave, and the sample rate is unchanged.
  const std::size_t n = 256;
  std::vector<double> slow(n);
  std::vector<double> slow_and_fast(n);
  for (std::size_t j = 0; j < n; ++j) {
    const double t = 2.0 * std::numbers::pi * static_cast<double>(j);
    slow[j] = 0.5 * std::cos(0.015625 * t);  // 4 oscillations in 256 samples
    slow_and_fast[j] = slow[j] + 0.3 * std::cos(0.375 * t);
  }
  const std::filesystem::path input = TempFile("run_input.wav");
  WavWriter<double>(OutOfRangePolicy::kClamp, 24)
      .Write(Sound<double>({MakeData1D(slow), MakeData1D(slow_and_fast)},
                           22050),
             input);
  const std::filesystem::path output = TempFile("run_output.wav");

  signal_processing::Run(LowPassConfig(input, output));

  const Sound<double> result = WavReader<double>().Read(output);
  EXPECT_EQ(result.sample_rate(), 22050);
  ASSERT_EQ(result.num_channels(), 2u);
  for (std::size_t c = 0; c < 2; ++c) {
    for (std::size_t j = 0; j < n; ++j) {
      EXPECT_NEAR(result.channel(c)({j}), slow[j], 1e-4)
          << "channel " << c << ", sample " << j;
    }
  }
}

TEST(RunTest, RejectsDifferentInputAndOutputTypes) {
  EXPECT_THROW(signal_processing::Run(LowPassConfig("a.pgm", "b.wav")), std::invalid_argument);
}

TEST(RunTest, RejectsAnUnsupportedFileType) {
  EXPECT_THROW(signal_processing::Run(LowPassConfig("a.png", "b.png")), std::invalid_argument);
}

TEST(RunTest, ConfigurationErrorsComeBeforeReadingTheInput) {
  // The input does not exist, but the unknown filter is reported first
  // (std::invalid_argument from the factory, not std::runtime_error from the
  // reader): every part is built before anything is read
  Config config = LowPassConfig(TempFile("missing.pgm"), TempFile("x.pgm"));
  config.filters[0].type = "bandpass";
  EXPECT_THROW(signal_processing::Run(config), std::invalid_argument);
}

TEST(RunTest, ContourOnASoundIsRejected) {
  Config config;
  config.input = TempFile("missing.wav");
  config.output = TempFile("x.wav");
  AnalysisSpec contour;
  contour.type = "contour";
  config.analyses.push_back(contour);
  EXPECT_THROW(signal_processing::Run(config), std::invalid_argument);
}

}  // namespace
}  // namespace signal_processing
