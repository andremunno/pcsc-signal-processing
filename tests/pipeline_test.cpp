/// @file
/// @brief Tests of Pipeline::Process with fake parts: the order of the steps,
/// which signal each analysis sees, and the input background of the plots
///
/// The pipeline only knows the abstract interfaces, so it can be tested
/// without files: a fake reader returns a fixed image, a fake writer and a
/// fake output keep what they receive.

#include "orchestration/pipeline.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <memory>
#include <numeric>
#include <optional>
#include <span>
#include <utility>
#include <vector>

#include "analysis/analysis.h"
#include "analysis/output.h"
#include "analysis/plot.h"
#include "data/image.h"
#include "io/reader.h"
#include "io/writer.h"
#include "processing/fourier_filter.h"
#include "processing/high_pass_mask.h"
#include "test_helpers.h"

namespace signal_processing {
namespace {

using ImagePipeline = Pipeline<Image<double>>;

// 4 x 4 image: mean 0.5 plus a checkerboard of amplitude 0.25
Image<double> TestImage() {
  Data<double, 2> channel({4, 4});
  for (std::size_t r = 0; r < 4; ++r) {
    for (std::size_t c = 0; c < 4; ++c) {
      channel({r, c}) = 0.5 + ((r + c) % 2 == 0 ? 0.25 : -0.25);
    }
  }
  return Image<double>({channel});
}

double Mean(const Data<double, 2>& channel) {
  return std::accumulate(channel.begin(), channel.end(), 0.0) /
         static_cast<double>(channel.size());
}

class FakeReader final : public Reader<Image<double>> {
 public:
  Image<double> Read(const std::filesystem::path&) const override {
    return TestImage();
  }
};

// Keeps a copy of the written image in *written (owned by the test)
class FakeWriter final : public Writer<Image<double>> {
 public:
  explicit FakeWriter(std::optional<Image<double>>* written)
      : written_(written) {}
  void Write(const Image<double>& signal,
             const std::filesystem::path&) const override {
    *written_ = signal;
  }

 private:
  std::optional<Image<double>>* written_;
};

// Records the mean of every channel it analyses in *means, and returns a plot
// whose background is the analysed channel
class MeanAnalysis final : public Analysis<double, 2> {
 public:
  explicit MeanAnalysis(std::vector<double>* means) : means_(means) {}

 protected:
  Plot ComputeChannel(const Data<double, 2>& channel) const override {
    means_->push_back(Mean(channel));
    Plot plot;
    plot.background = channel;
    return plot;
  }

 private:
  std::vector<double>* means_;
};

// Keeps a copy of the plots it is asked to show in *shown
class FakeOutput final : public Output {
 public:
  explicit FakeOutput(std::vector<Plot>* shown) : shown_(shown) {}
  void Show(std::span<const Plot> plots) const override {
    shown_->insert(shown_->end(), plots.begin(), plots.end());
  }

 private:
  std::vector<Plot>* shown_;
};

// High-pass filter that removes the mean (frequency 0) and keeps the
// checkerboard (frequency sqrt(0.5))
std::vector<std::unique_ptr<Filter<double, 2>>> RemoveMeanFilter() {
  std::vector<std::unique_ptr<Filter<double, 2>>> filters;
  filters.push_back(std::make_unique<FourierFilter<double, 2>>(
      std::make_unique<HighPassMask<double>>(0.1)));
  return filters;
}

ImagePipeline::AnalysisStep MeanStep(std::vector<double>* means,
                                     AnalysisStage stage,
                                     std::vector<Plot>* shown = nullptr,
                                     bool input_background = false) {
  ImagePipeline::AnalysisStep step;
  step.analysis = std::make_unique<MeanAnalysis>(means);
  step.stage = stage;
  if (shown != nullptr) {
    step.output = std::make_unique<FakeOutput>(shown);
  }
  step.input_background = input_background;
  return step;
}

TEST(PipelineTest, InputAnalysesSeeTheSignalBeforeTheFilters) {
  std::vector<double> input_means;
  std::vector<double> output_means;
  std::optional<Image<double>> written;
  std::vector<ImagePipeline::AnalysisStep> steps;
  steps.push_back(MeanStep(&input_means, AnalysisStage::kInput));
  steps.push_back(MeanStep(&output_means, AnalysisStage::kOutput));

  const ImagePipeline pipeline(std::make_unique<FakeReader>(),
                               std::make_unique<FakeWriter>(&written),
                               RemoveMeanFilter(), std::move(steps));
  pipeline.Process("in.pgm", "out.pgm");

  ASSERT_EQ(input_means.size(), 1u);
  ASSERT_EQ(output_means.size(), 1u);
  EXPECT_NEAR(input_means[0], 0.5, 1e-12);   // before the high-pass
  EXPECT_NEAR(output_means[0], 0.0, 1e-12);  // after it
  ASSERT_TRUE(written.has_value());
  EXPECT_NEAR(Mean(written->channel(0)), 0.0, 1e-12);  // filtered result
}

TEST(PipelineTest, OutputPlotsCanBeDrawnOnTheInputImage) {
  std::vector<double> means;
  std::vector<Plot> shown;
  std::optional<Image<double>> written;
  std::vector<ImagePipeline::AnalysisStep> steps;
  steps.push_back(MeanStep(&means, AnalysisStage::kOutput, &shown,
                           /*input_background=*/true));

  const ImagePipeline pipeline(std::make_unique<FakeReader>(),
                               std::make_unique<FakeWriter>(&written),
                               RemoveMeanFilter(), std::move(steps));
  pipeline.Process("in.pgm", "out.pgm");

  // The analysis ran on the filtered image (mean 0) but the plot shows the
  // input image (mean 0.5)
  EXPECT_NEAR(means[0], 0.0, 1e-12);
  ASSERT_EQ(shown.size(), 1u);
  ASSERT_TRUE(shown[0].background.has_value());
  EXPECT_NEAR(Mean(*shown[0].background), 0.5, 1e-12);
}

TEST(PipelineTest, WithoutFiltersTheInputIsWrittenUnchanged) {
  std::optional<Image<double>> written;
  const ImagePipeline pipeline(std::make_unique<FakeReader>(),
                               std::make_unique<FakeWriter>(&written), {}, {});
  pipeline.Process("in.pgm", "out.pgm");
  ASSERT_TRUE(written.has_value());
  const Image<double> expected = TestImage();
  for (std::size_t i = 0; i < 16; ++i) {
    EXPECT_EQ(written->channel(0).values()[i], expected.channel(0).values()[i]);
  }
}

}  // namespace
}  // namespace signal_processing
