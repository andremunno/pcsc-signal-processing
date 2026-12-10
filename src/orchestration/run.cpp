/// @file
/// @brief Implementation of Run: picks the file format from the extension and
/// runs its pipeline

#include "orchestration/run.h"

#include <filesystem>
#include <stdexcept>
#include <string>
#include <string_view>

#include "orchestration/factory.h"
#include "orchestration/pipeline.h"

namespace signal_processing {
namespace {
/// @brief Creates the parent directories of a file if they do not exist
/// @param file Path of a file that will be written
void CreateParentDirectories(const std::filesystem::path& file) {
  if (file.has_parent_path()) {
    std::filesystem::create_directories(file.parent_path());
  }
}

/// @brief Builds the pipeline for one file format and runs it
///
/// The format builds the reader and the writer, the factory the filters and
/// the analyses. The pipeline then reads, analyses, filters and writes.
/// The directories of the output file and of the plots are created first.
/// @tparam F File format of the input and output (PgmFormat or WavFormat)
/// @param config Configuration of the run
template <FileFormat F>
void RunPipeline(const Config& config) {
  using S = typename F::Signal;
  CreateParentDirectories(config.output);
  for (const AnalysisSpec& analysis : config.analyses) {
    if (analysis.plot) {
      CreateParentDirectories(*analysis.plot);
    }
  }
  const Pipeline<S> pipeline(F::MakeReader(), F::MakeWriter(config),
                             MakeFilters<S>(config.filters),
                             MakeAnalysisSteps<S>(config.analyses));
  pipeline.Process(config.input, config.output);
}

/// @brief Runs the pipeline of format @p F if @p extension is its extension
/// @tparam F File format to try
/// @param config Configuration of the run
/// @param extension Extension of the input file, with the dot
/// @return true if the format matched (and was run), false otherwise
template <FileFormat F>
bool RunIfMatches(const Config& config, const std::string& extension) {
  if (extension != F::kExtension) {
    return false;
  }
  RunPipeline<F>(config);
  return true;
}

/// @brief Runs the first format of the list whose extension matches
///
/// The fold expression (... || ...) expands, at compile time, into one call of
/// RunIfMatches per format, joined by ||: they are tried in order, and the
/// first one that matches stops the others.
/// @tparam Formats File formats that the program supports
/// @param config Configuration of the run
/// @param extension Extension of the input file, with the dot
/// @throws std::invalid_argument If no format has this extension
template <FileFormat... Formats>
void RunFormat(const Config& config, const std::string& extension) {
  if ((RunIfMatches<Formats>(config, extension) || ...)) {
    return;
  }
  // The message lists the supported extensions, taken from the formats
  std::string expected;
  for (const std::string_view supported : {Formats::kExtension...}) {
    if (!expected.empty()) {
      expected += " or ";
    }
    expected += supported;
  }
  throw std::invalid_argument("Unsupported file type \"" + extension +
                              "\" (expected " + expected + ")");
}
}  // namespace

void Run(const Config& config) {
  const std::string input_ext = config.input.extension().string();
  const std::string output_ext = config.output.extension().string();
  if (input_ext != output_ext) {
    throw std::invalid_argument(
        "Input and output must have the same file type, got \"" + input_ext +
        "\" and \"" + output_ext + "\"");
  }
  // The file formats the program supports: a new format is added here
  RunFormat<PgmFormat<double>, WavFormat<double>>(config, input_ext);
}
}  // namespace signal_processing
