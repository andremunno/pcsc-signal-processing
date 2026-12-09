/// @file
/// @brief Configuration of a run, read from a TOML file

#ifndef PCSC_PROJECT_ORCHESTRATION_CONFIG_H_
#define PCSC_PROJECT_ORCHESTRATION_CONFIG_H_

#include <cstddef>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "io/writer.h"

namespace signal_processing {

/// @brief Stage of the pipeline where the analysis must be computed
enum class AnalysisStage {
  kInput,   ///< On the signal as read, before the filters
  kOutput,  ///< On the filtered signal, before writing it
};

/// @brief A filter to apply, as written in a [[filters]] table
struct FilterSpec {
  std::string type;     ///< Kind of filter: "lowpass" or "highpass"
  double cutoff = 0.0;  ///< Cutoff frequency
};

/// @brief An analysis to compute, as written in an [[analyses]] table
struct AnalysisSpec {
  std::string type;      ///< Kind of analysis: "histogram" or "contour"
  std::size_t bins = 0;  ///< Number of bins of the histogram
  double level = 0.0;    ///< Level of the contours (ignored if level_auto)
  /// True if the contour level is chosen from the image (Otsu's method)
  bool level_auto = false;
  AnalysisStage stage = AnalysisStage::kOutput;  ///< When it is computed
  /// True if the plots are drawn on the input image instead of the analysed
  /// one (key background = "input"; the default is "analysed")
  bool input_background = false;
  /// Title of the plot; empty means a default title chosen from the stage
  std::optional<std::string> title;
  /// Where to plot the result: empty means no plot, an empty path opens a
  /// window ("show"), otherwise the path of the PNG file
  std::optional<std::filesystem::path> plot;
};

/// @brief Everything a run needs: files, filters, output options, analyses
struct Config {
  std::filesystem::path input;   ///< Signal to read (.pgm or .wav)
  std::filesystem::path output;  ///< Where to write the processed signal
  /// Handling of values outside the range of the output format
  OutOfRangePolicy policy = OutOfRangePolicy::kClamp;
  /// Max value of the output PGM (default 255); empty means "auto", i.e. the
  /// max value of the input file
  /// Max value of the output PGM, used unless max_value_auto is true
  int max_value = 255;
  /// If true, the output PGM uses the max value of the input file ("auto")
  bool max_value_auto = false;
  std::vector<FilterSpec> filters;     ///< Filters, applied in this order
  std::vector<AnalysisSpec> analyses;  ///< Analyses to compute (may be empty)
};

/// @brief Reads and validates a configuration file in TOML format
/// @param path Path to the .toml file
/// @return The configuration, with defaults for the optional keys
/// @throws std::runtime_error If the file cannot be opened or is not valid
///         TOML
/// @throws std::invalid_argument If a required key is missing, a key is
///         unknown or a value is not valid
Config ReadConfig(const std::filesystem::path& path);

}  // namespace signal_processing

#endif  // PCSC_PROJECT_ORCHESTRATION_CONFIG_H_