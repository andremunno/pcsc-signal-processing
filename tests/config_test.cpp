/// @file
/// @brief Tests of ReadConfig: a complete file, the defaults, and the errors
/// reported for invalid files

#include "orchestration/config.h"

#include <gtest/gtest.h>

#include <exception>
#include <filesystem>
#include <fstream>
#include <ostream>
#include <stdexcept>
#include <string>

#include "test_helpers.h"

namespace signal_processing {
namespace {

// Writes text into a temporary .toml file and returns its path
std::filesystem::path WriteToml(const std::string& name,
                                const std::string& text) {
  const std::filesystem::path path = test_helpers::TempFile(name + ".toml");
  std::ofstream(path) << text;
  return path;
}

TEST(ConfigTest, ReadsACompleteFile) {
  const Config config = ReadConfig(WriteToml("complete", R"(
input = "in.pgm"
output = "out/result.pgm"
policy = "rescale"
max_value = "auto"

[[filters]]
type = "lowpass"
cutoff = 0.2

[[filters]]
type = "highpass"
cutoff = 0.01

[[analyses]]
type = "histogram"
bins = 32
stage = "input"
title = "Before"

[[analyses]]
type = "contour"
level = "auto"
background = "input"
plot = "show"
)"));
  EXPECT_EQ(config.input, "in.pgm");
  EXPECT_EQ(config.output, "out/result.pgm");
  EXPECT_EQ(config.policy, OutOfRangePolicy::kRescale);
  EXPECT_TRUE(config.max_value_auto);

  ASSERT_EQ(config.filters.size(), 2u);  // in the order of the file
  EXPECT_EQ(config.filters[0].type, "lowpass");
  EXPECT_DOUBLE_EQ(config.filters[0].cutoff, 0.2);
  EXPECT_EQ(config.filters[1].type, "highpass");

  ASSERT_EQ(config.analyses.size(), 2u);
  EXPECT_EQ(config.analyses[0].bins, 32u);
  EXPECT_EQ(config.analyses[0].stage, AnalysisStage::kInput);
  EXPECT_EQ(config.analyses[0].title, "Before");
  EXPECT_FALSE(config.analyses[0].plot.has_value());  // no plot requested

  EXPECT_TRUE(config.analyses[1].level_auto);
  EXPECT_TRUE(config.analyses[1].input_background);
  EXPECT_EQ(config.analyses[1].stage, AnalysisStage::kOutput);  // default
  ASSERT_TRUE(config.analyses[1].plot.has_value());
  EXPECT_TRUE(config.analyses[1].plot->empty());  // "show": a window
}

TEST(ConfigTest, OptionalKeysKeepTheirDefaults) {
  const Config config = ReadConfig(WriteToml("minimal", R"(
input = "a.wav"
output = "b.wav"
)"));
  EXPECT_EQ(config.policy, OutOfRangePolicy::kClamp);
  EXPECT_EQ(config.max_value, 255);
  EXPECT_FALSE(config.max_value_auto);
  EXPECT_TRUE(config.filters.empty());
  EXPECT_TRUE(config.analyses.empty());
}

TEST(ConfigTest, ReadsAFixedContourLevel) {
  const Config config = ReadConfig(WriteToml("level", R"(
input = "a.pgm"
output = "b.pgm"
[[analyses]]
type = "contour"
level = 0.3
)"));
  EXPECT_FALSE(config.analyses[0].level_auto);
  EXPECT_DOUBLE_EQ(config.analyses[0].level, 0.3);
}

TEST(ConfigTest, RejectsAMissingFile) {
  EXPECT_THROW(ReadConfig(test_helpers::TempFile("does_not_exist.toml")),
               std::runtime_error);
}

TEST(ConfigTest, RejectsInvalidToml) {
  EXPECT_THROW(ReadConfig(WriteToml("syntax", "input = \"a.pgm\n")),
               std::exception);
}

// Each of these files has exactly one error
struct InvalidCase {
  std::string name;
  std::string text;
};

// Shows the name of the case (instead of its bytes) in the test output
void PrintTo(const InvalidCase& invalid, std::ostream* os) {
  *os << invalid.name;
}

class InvalidConfigTest : public ::testing::TestWithParam<InvalidCase> {};

TEST_P(InvalidConfigTest, IsRejected) {
  const InvalidCase& invalid = GetParam();
  EXPECT_THROW(ReadConfig(WriteToml(invalid.name, invalid.text)),
               std::invalid_argument);
}

INSTANTIATE_TEST_SUITE_P(
    ConfigTest, InvalidConfigTest,
    ::testing::Values(
        InvalidCase{"no_output", "input = \"a.pgm\"\n"},
        InvalidCase{"input_not_string", "input = 3\noutput = \"b.pgm\"\n"},
        InvalidCase{"bad_policy",
                    "input = \"a\"\noutput = \"b\"\npolicy = \"wrap\"\n"},
        InvalidCase{"bad_max_value",
                    "input = \"a\"\noutput = \"b\"\nmax_value = -1\n"},
        InvalidCase{"filter_without_cutoff",
                    "input = \"a\"\noutput = \"b\"\n"
                    "[[filters]]\ntype = \"lowpass\"\n"},
        InvalidCase{"filters_not_array",
                    "input = \"a\"\noutput = \"b\"\n"
                    "[filters]\ntype = \"lowpass\"\ncutoff = 0.1\n"},
        InvalidCase{"histogram_without_bins",
                    "input = \"a\"\noutput = \"b\"\n"
                    "[[analyses]]\ntype = \"histogram\"\n"},
        InvalidCase{"histogram_zero_bins",
                    "input = \"a\"\noutput = \"b\"\n"
                    "[[analyses]]\ntype = \"histogram\"\nbins = 0\n"},
        InvalidCase{"contour_bad_level",
                    "input = \"a\"\noutput = \"b\"\n"
                    "[[analyses]]\ntype = \"contour\"\nlevel = \"high\"\n"},
        InvalidCase{"bad_stage",
                    "input = \"a\"\noutput = \"b\"\n[[analyses]]\n"
                    "type = \"histogram\"\nbins = 4\nstage = \"middle\"\n"},
        InvalidCase{"bad_background",
                    "input = \"a\"\noutput = \"b\"\n[[analyses]]\n"
                    "type = \"contour\"\nlevel = 0.5\nbackground = \"x\"\n"}),
    [](const ::testing::TestParamInfo<InvalidCase>& info) {
      return info.param.name;
    });

}  // namespace
}  // namespace signal_processing
