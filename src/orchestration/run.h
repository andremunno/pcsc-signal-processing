/// @file
/// @brief Run: entry point that executes one job described by a Config
#ifndef PCSC_PROJECT_ORCHESTRATION_RUN_H_
#define PCSC_PROJECT_ORCHESTRATION_RUN_H_

#include "orchestration/config.h"

namespace signal_processing {

/// @brief Runs the job described by a configuration.
///
/// Chooses the kind of signal from the input file's extension (.pgm for an
/// image, .wav for a sound), builds the matching pipeline and runs it
/// @param config Configuration of the run, as returned by ReadConfig
/// @throws std::invalid_argument If the input and output extensions differ, or
/// if the extension is neither .pgm nor .wav
/// @throws std::runtime_error If a file cannot be read or written
/// @note The directories of the output file and of the plots are created if
/// they do not exist
void Run(const Config& config);

}  // namespace signal_processing

#endif  // PCSC_PROJECT_ORCHESTRATION_RUN_H_
