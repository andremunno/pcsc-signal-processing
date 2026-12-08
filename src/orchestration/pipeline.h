/// @file
/// @brief Pipeline: runs one processing job (read, analyse, filter, analyse,
/// write) on one kind of signal

#ifndef PCSC_PROJECT_ORCHESTRATION_PIPELINE_H_
#define PCSC_PROJECT_ORCHESTRATION_PIPELINE_H_

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <filesystem>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

#include "analysis/analysis.h"
#include "analysis/output.h"
#include "analysis/plot.h"
#include "data/data.h"
#include "data/signal_type.h"
#include "io/reader.h"
#include "io/writer.h"
#include "orchestration/config.h"
#include "processing/filter.h"

namespace signal_processing {
/// @brief Owns the parts of a job and runs them in order on one signal
///
/// The parts (reader, writer, filters, analyses) are built by the factory and
/// handed in through the constructor. The pipeline only sees their abstract
/// types, so new formats, filters or analyses need no change here
///
/// @tparam S Signal type processed by this pipeline (ex: Image<double> or
/// Sound<double>)
template <SignalType S>
class Pipeline {
 public:
  using T = typename S::SampleType;                ///< Sample type of S
  static constexpr std::size_t N = S::kDimension;  ///< Dimension of S

  /// @brief One analysis requested by the user, with when to run it and where
  /// to show its result
  struct AnalysisStep {
    std::unique_ptr<Analysis<T, N>> analysis;  ///< What to compute
    AnalysisStage stage =
        AnalysisStage::kOutput;  ///< Before or after the filters
    std::unique_ptr<Output>
        output;  ///< Where to show the plots. Empty means no plot
    /// Draw the plots on the input image instead of the analysed one (only
    /// for images, and only for plots that have a background)
    bool input_background = false;
  };

  /// @brief Creates a pipeline from its parts (all with std::move)
  /// @param reader Reads the input file (must not be null)
  /// @param writer Writes the output file (must not be null)
  /// @param filters Filters applied in this order (none should be null)
  /// @param analyses Analyses to run (none should have a null analysis)
  /// @note Null parts are programmer errors, checked by assert.
  Pipeline(std::unique_ptr<Reader<S>> reader, std::unique_ptr<Writer<S>> writer,
           std::vector<std::unique_ptr<Filter<T, N>>> filters,
           std::vector<AnalysisStep> analyses)
      : reader_(std::move(reader)),
        writer_(std::move(writer)),
        filters_(std::move(filters)),
        analyses_(std::move(analyses)) {
    // unique_ptr converts to bool: true if it owns an object, false if null
    assert(reader_ && "Pipeline needs a reader");
    assert(writer_ && "Pipeline needs a writer");
    // The whole check is inside assert, so it disappears in Release (NDEBUG)
    assert(std::ranges::none_of(filters_,
                                [](const auto& filter) { return !filter; }) &&
           "Pipeline received an empty filter");
    assert(std::ranges::none_of(
               analyses_,
               [](const AnalysisStep& step) { return !step.analysis; }) &&
           "Pipeline received an empty analysis");
  }

  /// @brief Processes one file: the whole job, from reading to writing
  ///
  /// Reads the input, runs the input stage analyses, applies every filter in
  /// order, runs the output stage analyses, then writes the result
  /// @param input Path of the signal to read
  /// @param output Path where the processed signal is written
  /// @throws Whatever the parts throw (ex: std::runtime_error if a file cannot
  /// be read or written). Nothing is written if a step fails
  void Process(const std::filesystem::path& input,
               const std::filesystem::path& output) const {
    S signal = reader_->Read(input);
    RunAnalysis(signal, AnalysisStage::kInput, signal);
    // The filters change the signal in place: keep a copy of the input only if
    // an output analysis draws on it (no copy otherwise)
    std::optional<S> original;
    if (NeedsInputBackground()) {
      original = signal;
    }
    for (const auto& filter : filters_) {
      filter->Apply(signal);
    }
    if (original) {
      RunAnalysis(signal, AnalysisStage::kOutput, *original);
    } else {
      RunAnalysis(signal, AnalysisStage::kOutput, signal);
    }
    writer_->Write(signal, output);
  }

 private:
  /// @brief Runs the analyses of one stage and shows their plots
  /// @param signal Signal to analyse (read only)
  /// @param stage Which analyses to run (before or after the filters)
  /// @param input Input signal, used as background by the steps that ask for
  /// it (the same object as @p signal when there is no copy)
  void RunAnalysis(const S& signal, AnalysisStage stage,
                   const S& input) const {
    // there might be more than one plot for each stage
    for (const AnalysisStep& step : analyses_) {
      if (step.stage != stage) {
        continue;  // continue jumps to the next step
      }
      std::vector<Plot> plots = step.analysis->Analyze(signal);
      if (step.input_background) {
        UseAsBackground(input, plots);
      }
      if (step.output) {
        step.output->Show(plots);
      }
    }
  }

  /// @brief Tells if a copy of the input must be kept for the output stage
  /// @return True if an output stage analysis draws on the input signal
  bool NeedsInputBackground() const {
    return std::ranges::any_of(analyses_, [](const AnalysisStep& step) {
      return step.stage == AnalysisStage::kOutput && step.input_background;
    });
  }

  /// @brief Replaces the background of each plot with the matching channel of
  /// @p input (plot i shows channel i)
  ///
  /// Only images have a background: for other signals nothing changes. Plots
  /// without a background (ex: histograms) are left unchanged.
  /// @param input Input signal, whose channels become the backgrounds
  /// @param plots Plots of one analysis, modified in place
  static void UseAsBackground(const S& input, std::vector<Plot>& plots) {
    if constexpr (N == 2) {
      for (std::size_t i = 0; i < plots.size(); ++i) {
        if (!plots[i].background) {
          continue;
        }
        const Data<T, 2>& channel = input.channel(i);
        Data<double, 2> background(channel.shape());
        std::copy(channel.begin(), channel.end(), background.begin());
        plots[i].background = std::move(background);
      }
    }
  }

  std::unique_ptr<Reader<S>> reader_;                   ///< Reads the input
  std::unique_ptr<Writer<S>> writer_;                   ///< Writes the output
  std::vector<std::unique_ptr<Filter<T, N>>> filters_;  ///< Applies in order
  std::vector<AnalysisStep> analyses_;                  ///< Requested analyses
};
}  // namespace signal_processing

#endif  // PCSC_PROJECT_ORCHESTRATION_PIPELINE_H_
