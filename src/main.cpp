/// @file
/// @brief Entry point: runs the job described by a TOML configuration file
///
/// Usage: signal_processing <config.toml>
///
/// The configuration chooses the input and output files, the filters and the
/// analyses, so the behaviour changes without recompiling.

#include <cstdlib>
#include <exception>
#include <iostream>

#include "orchestration/config.h"
#include "orchestration/run.h"

int main(int argc, char* argv[]) {
  // checks if the number of fords in the command line are 2 (program name + TOML file)
  if (argc != 2) {
    std::cerr << "usage: " << argv[0] << " <config.toml>\n";
    return EXIT_FAILURE;
  }

  try {
    const signal_processing::Config config =
        signal_processing::ReadConfig(argv[1]);
    signal_processing::Run(config);
  } catch (const std::exception& error) {
    std::cerr << "error: " << error.what() << "\n";
    return EXIT_FAILURE;
  }

  return EXIT_SUCCESS;
}
