/// @file
/// @brief Pipeline: runs one processing job (read, analyse, filter, analyse,
/// write) on one kind of signal

#ifndef PCSC_PROJECT_ORCHESTRATION_PIPELINE_H_
#define PCSC_PROJECT_ORCHESTRATION_PIPELINE_H_

#include <cassert>
#include <cstddef>
#include <filesystem>
#include <memory>
#include <utility>
#include <vector>

#include "analysis/analysis.h"
#include "analysis/output.h"
#include "analysis/plot.h"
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
    assert(reader_ && "Pipeline needs a reader");
    assert(writer_ && "Pipeline needs a writer");
    for (const auto& filter : filters_) {
      assert(filter && "Pipeline received an empty filter");
    }
    for (const AnalysisStep& step : analyses_) {
      assert(step.analysis && "Pipeline received an empty analysis");
    }
  }

  /// @brief Runs the whole job on one file
  ///
  /// Reads the input, runs the input stage analyses, applied every filter in
  /// order, runs the output stage analyses, then writes the result
  /// @param input Path of the signal to read
  /// @param output Path where the processed signal is written
  /// @throws Whatever the parts throw (ex: std::runtime_error if a file cannot
  /// be read or written). Nothing is written if a step fails
  void Run(const std::filesystem::path& input,
           const std::filesystem::path& output) const {
    S signal = reader_->Read(input);
    RunAnalysis(signal, AnalysisStage::kInput);
    for (const auto& filter : filters_) {
      filter->Apply(signal);
    }
    RunAnalysis(signal, AnalysisStage::kOutput);
    writer_->Write(signal, output);
  }

 private:
  /// @brief Runs the analyses of one stage and shows their plots
  /// @param signal Signal to analyse (read only)
  /// @param stage Which analyses to run (before or after the filters)
  void RunAnalysis(const S& signal, AnalysisStage stage) const {
    // there might be more than one plot for each stage
    for (const AnalysisStep& step : analyses_) {
      if (step.stage != stage) {
        continue;  // continue jumps to the next step
      }
      const std::vector<Plot> plots = step.analysis->Analyze(signal);
      if (step.output) {
        step.output->Show(plots);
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
