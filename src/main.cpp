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

/// @brief Reads the configuration file given on the command line and runs it
///
/// Every exception is caught here and printed on std::cerr.
/// @param argc Number of command line arguments (must be 2)
/// @param argv Program name, then the path of the .toml file
/// @return EXIT_SUCCESS, or EXIT_FAILURE if the usage is wrong or the run
/// fails
int main(int argc, char* argv[]) {
  // Two words on the command line: the program name and the TOML file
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
