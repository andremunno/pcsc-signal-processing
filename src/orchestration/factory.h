/// @file
/// @brief Factory: builds the parts of a Pipeline (reader, writer, filters,
/// analyses) from a Config
///
/// The only place that knows the concrete classes. The pipeline only sees their
/// abstract types. Adding a filter or an analysis means adding one branch here;
/// adding a file format means adding one struct like PgmFormat here and its
/// name to the list in Run.

#ifndef PCSC_PROJECT_ORCHESTRATION_FACTORY_H_
#define PCSC_PROJECT_ORCHESTRATION_FACTORY_H_

#include <concepts>
#include <cstddef>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "analysis/contour_analysis.h"
#include "analysis/gnuplot_output.h"
#include "analysis/histogram_analysis.h"
#include "analysis/plot_labels.h"
#include "data/image.h"
#include "data/signal_type.h"
#include "data/sound.h"
#include "io/pgm_reader.h"
#include "io/pgm_writer.h"
#include "io/wav_reader.h"
#include "io/wav_writer.h"
#include "orchestration/config.h"
#include "orchestration/pipeline.h"
#include "processing/fourier_filter.h"
#include "processing/high_pass_mask.h"
#include "processing/low_pass_mask.h"

namespace signal_processing {
/// @brief What a file format must provide to be run by Run (see run.cpp)
///
/// A file format is a struct that describes one kind of file: its extension,
/// the type of signal it holds, and how to build its reader and its writer.
/// Run only knows a list of formats: adding a format means writing one such
/// struct and adding it to that list, nothing else changes.
template <typename F>
concept FileFormat =
    SignalType<typename F::Signal> && requires(const Config& config) {
      { F::kExtension } -> std::convertible_to<std::string_view>;
      {
        F::MakeReader()
      } -> std::same_as<std::unique_ptr<Reader<typename F::Signal>>>;
      {
        F::MakeWriter(config)
      } -> std::same_as<std::unique_ptr<Writer<typename F::Signal>>>;
    };

/// @brief PGM files: grayscale images, read by PgmReader, written by PgmWriter
/// @tparam T Sample type (float or double)
template <std::floating_point T>
struct PgmFormat {
  /// Extension of the files, with the dot
  static constexpr std::string_view kExtension = ".pgm";
  /// Type of signal stored in the files
  using Signal = Image<T>;

  /// @brief Creates the reader of PGM files
  /// @return A new PgmReader
  static std::unique_ptr<Reader<Signal>> MakeReader() {
    // make_unique creates the object on the heap and returns the unique_ptr
    // that owns it
    return std::make_unique<PgmReader<T>>();
  }

  /// @brief Creates the writer of PGM files, with the output options
  /// @param config Configuration: out of range policy and max value (or auto
  /// to copy the max value of the input file)
  /// @return A new PgmWriter
  /// @throws std::runtime_error If max_value is auto and the input file cannot
  /// be read
  static std::unique_ptr<Writer<Signal>> MakeWriter(const Config& config) {
    int max_value = config.max_value;
    if (config.max_value_auto) {
      max_value = ReadPgmMaxValue(config.input);
    }
    return std::make_unique<PgmWriter<T>>(config.policy, max_value);
  }
};

/// @brief WAV files: sounds, read by WavReader, written by WavWriter
/// @tparam T Sample type (float or double)
template <std::floating_point T>
struct WavFormat {
  /// Extension of the files, with the dot
  static constexpr std::string_view kExtension = ".wav";
  /// Type of signal stored in the files
  using Signal = Sound<T>;

  /// @brief Creates the reader of WAV files
  /// @return A new WavReader
  static std::unique_ptr<Reader<Signal>> MakeReader() {
    return std::make_unique<WavReader<T>>();
  }

  /// @brief Creates the writer of WAV files (16-bit PCM)
  /// @param config Configuration: out of range policy
  /// @return A new WavWriter
  static std::unique_ptr<Writer<Signal>> MakeWriter(const Config& config) {
    return std::make_unique<WavWriter<T>>(config.policy);
  }
};

/// @brief Creates the filters requested in the configuration, in order
/// @tparam S Signal type the filters will process
/// @param specs Filters as written in the [[filters]] tables
/// @return One FourierFilter per spec, with a low pass or high pass mask
/// @throws std::invalid_argument If a filter type is unknown or a cutoff is not
/// positive
template <SignalType S>
std::vector<std::unique_ptr<Filter<typename S::SampleType, S::kDimension>>>
MakeFilters(const std::vector<FilterSpec>& specs) {
  using T = typename S::SampleType;
  constexpr std::size_t N = S::kDimension;
  std::vector<std::unique_ptr<Filter<T, N>>> filters;
  for (const FilterSpec& spec : specs) {
    const T cutoff = static_cast<T>(spec.cutoff);
    std::unique_ptr<Mask<T>> mask;
    if (spec.type == "lowpass") {
      mask = std::make_unique<LowPassMask<T>>(cutoff);
    } else if (spec.type == "highpass") {
      mask = std::make_unique<HighPassMask<T>>(cutoff);
    } else {
      throw std::invalid_argument("Unknown filter type \"" + spec.type + "\"");
    }
    filters.push_back(std::make_unique<FourierFilter<T, N>>(std::move(mask)));
  }
  return filters;
}

/// @brief Creates the analyses requested in the configuration
///
/// Each step gets a HistogramAnalysis or a ContourAnalysis, its stage, and a
/// GnuplotOutput if a plot was requested (window or PNG file). Without a
/// title, a default one is chosen from the stage.
/// @tparam S Signal type the analyses will process
/// @param specs Analyses as written in the [[analyses]] tables
/// @return One Pipeline step per spec, in order
/// @throws std::invalid_argument If an analysis type is unknown, the number
/// of bins is 0, or a contour analysis is requested for a sound
template <SignalType S>
std::vector<typename Pipeline<S>::AnalysisStep> MakeAnalysisSteps(
    const std::vector<AnalysisSpec>& specs) {
  using T = typename S::SampleType;
  constexpr std::size_t N = S::kDimension;
  std::vector<typename Pipeline<S>::AnalysisStep> steps;
  for (const AnalysisSpec& spec : specs) {
    std::string stage_name = "output";
    if (spec.stage == AnalysisStage::kInput) {
      stage_name = "input";
    }
    typename Pipeline<S>::AnalysisStep step;
    if (spec.type == "histogram") {
      // Images store intensities, sounds store amplitudes (can be negative)
      std::string x_label = "Amplitude";
      if constexpr (N == 2) {
        x_label = "Intensity";
      }
      PlotLabels labels{
          .title = spec.title.value_or("Histogram of the " + stage_name),
          .x_label = x_label,
          .y_label = "Probability"};
      step.analysis = std::make_unique<HistogramAnalysis<T, N>>(
          spec.bins, std::move(labels));
    } else if (spec.type == "contour") {
      // ContourAnalysis only exists for images (N = 2): for a sound, this
      // branch is not compiled and the error is reported at run time
      if constexpr (N == 2) {
        PlotLabels labels{
            .title = spec.title.value_or("Contours of the " + stage_name),
            .x_label = "Column",
            .y_label = "Row"};
        step.analysis = std::make_unique<ContourAnalysis<T>>(
            spec.level, spec.level_auto, std::move(labels));
      } else {
        throw std::invalid_argument("Contour analysis needs an image (.pgm)");
      }
    } else {
      throw std::invalid_argument("Unknown analysis step type \"" + spec.type +
                                  "\"");
    }
    step.stage = spec.stage;
    step.input_background = spec.input_background;
    if (spec.plot) {
      step.output = std::make_unique<GnuplotOutput>(*spec.plot);
    }
    steps.push_back(std::move(step));
  }
  return steps;
}
}  // namespace signal_processing

#endif  // PCSC_PROJECT_ORCHESTRATION_FACTORY_H_
