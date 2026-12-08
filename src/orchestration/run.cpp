/// @file
/// @brief Implementation of Run: picks the pipeline type from the file
/// extension and runs it

#include "orchestration/run.h"

#include <filesystem>
#include <stdexcept>
#include <string>

#include "data/image.h"
#include "data/sound.h"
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

/// @brief Builds the pipeline for one kind of signal and runs it
///
/// The factory builds every part (reader, writer, filters, analyses) from the
/// configuration. The pipeline then reads, analyses, filters and writes.
/// The directories of the output file and of the plots are created first.
/// @tparam S Signal type to process (Image<double> or Sound<double>)
/// @param config Configuration of the run
template <SignalType S>
void RunPipeline(const Config& config) {
  CreateParentDirectories(config.output);
  for (const AnalysisSpec& analysis : config.analyses) {
    if (analysis.plot) {
      CreateParentDirectories(*analysis.plot);
    }
  }
  const Pipeline<S> pipeline(MakeReader<S>(), MakeWriter<S>(config),
                             MakeFilters<S>(config.filters),
                             MakeAnalysisSteps<S>(config.analyses));
  pipeline.Process(config.input, config.output);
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
  if (input_ext == ".pgm") {
    RunPipeline<Image<double>>(config);
  } else if (input_ext == ".wav") {
    RunPipeline<Sound<double>>(config);
  } else {
    throw std::invalid_argument("Unsupported file type \"" + input_ext +
                                "\" (expected .pgm or .wav)");
  }
}
}  // namespace signal_processing
