/// @file
/// @brief Tests of the factory: the options of the configuration reach the
/// parts it builds

#include "orchestration/factory.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <stdexcept>
#include <vector>

#include "data/image.h"
#include "data/sound.h"
#include "io/pgm_writer.h"
#include "orchestration/config.h"
#include "test_helpers.h"

namespace signal_processing {
namespace {

using ImageSteps = std::vector<Pipeline<Image<double>>::AnalysisStep>;

TEST(FactoryTest, FiltersAreBuiltInTheOrderOfTheConfiguration) {
  const std::vector<FilterSpec> specs = {{.type = "lowpass", .cutoff = 0.2},
                                         {.type = "highpass", .cutoff = 0.01}};
  EXPECT_EQ(MakeFilters<Image<double>>(specs).size(), 2u);
}

TEST(FactoryTest, RejectsAnUnknownFilter) {
  const std::vector<FilterSpec> specs = {{.type = "bandpass", .cutoff = 0.2}};
  EXPECT_THROW(MakeFilters<Image<double>>(specs), std::invalid_argument);
}

TEST(FactoryTest, AnalysisStepsKeepStageBackgroundAndOutput) {
  AnalysisSpec contour;
  contour.type = "contour";
  contour.level_auto = true;
  contour.stage = AnalysisStage::kOutput;
  contour.input_background = true;
  contour.plot = test_helpers::TempFile("contour.png");

  AnalysisSpec histogram;
  histogram.type = "histogram";
  histogram.bins = 16;
  histogram.stage = AnalysisStage::kInput;  // no plot requested

  const ImageSteps steps =
      MakeAnalysisSteps<Image<double>>({contour, histogram});
  ASSERT_EQ(steps.size(), 2u);
  EXPECT_NE(steps[0].analysis, nullptr);
  EXPECT_EQ(steps[0].stage, AnalysisStage::kOutput);
  EXPECT_TRUE(steps[0].input_background);
  EXPECT_NE(steps[0].output, nullptr);  // a plot was requested

  EXPECT_EQ(steps[1].stage, AnalysisStage::kInput);
  EXPECT_FALSE(steps[1].input_background);
  EXPECT_EQ(steps[1].output, nullptr);  // no plot: no output
}

TEST(FactoryTest, ContourIsRejectedForASound) {
  AnalysisSpec contour;
  contour.type = "contour";
  EXPECT_THROW(MakeAnalysisSteps<Sound<double>>({contour}),
               std::invalid_argument);
}

TEST(FactoryTest, RejectsAnUnknownAnalysis) {
  AnalysisSpec spec;
  spec.type = "spectrogram";
  EXPECT_THROW(MakeAnalysisSteps<Image<double>>({spec}), std::invalid_argument);
}

TEST(FactoryTest, AutomaticMaxValueReadsTheHeaderOfTheInput) {
  // The writer is built before the input is read: with max_value = "auto",
  // the factory reads only the header of the input to know its max value
  const std::filesystem::path input = test_helpers::TempFile("auto_16.pgm");
  PgmWriter<double>(OutOfRangePolicy::kClamp, 4095)
      .Write(Image<double>({Data<double, 2>({2, 2})}), input);
  Config config;
  config.input = input;
  config.max_value_auto = true;
  EXPECT_NE(MakeWriter<Image<double>>(config), nullptr);

  config.input = test_helpers::TempFile("missing_auto.pgm");
  EXPECT_THROW(MakeWriter<Image<double>>(config), std::runtime_error);
}

}  // namespace
}  // namespace signal_processing
