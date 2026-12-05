/// @file
/// @brief Abstract interface for the reader

#ifndef PCSC_PROJECT_IO_READER_H_
#define PCSC_PROJECT_IO_READER_H_

#include <filesystem>

#include "data/signal_type.h"

namespace signal_processing {
/// @brief An interface to read a signal from the file path and normalize it
///
/// @tparam S Type of the signal produced, e.g. Image or Sound
template <SignalType S>
class Reader {
 public:
  /// @brief Virtual destructor, so that a derived reader is destroyed
  /// correctly through a pointer to Reader
  virtual ~Reader() = default;

  /// @brief Reads the file at path and returns the signal it contains
  /// @param path Path to the input file
  /// @return The signal read from the file, with sample values normalized
  ///         to the range of S (see the concrete reader)
  /// @throws std::runtime_error If the file is missing or corrupted
  virtual S Read(const std::filesystem::path& path) const = 0;
};
}  // namespace signal_processing

#endif  // PCSC_PROJECT_IO_READER_H_
