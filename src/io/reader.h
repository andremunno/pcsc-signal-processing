/// @file
/// @brief Abstract interface for the reader
///

#ifndef PCSC_PROJECT_IO_READER_H_
#define PCSC_PROJECT_IO_READER_H_

#include <filesystem>

namespace signal_processing {
/// @brief An interface to read a signal from the file path and normalize it
///
/// @tparam T Type of the signal produced, e.g. Image or Sound
template <typename T>
class Reader {
 public:
  /// @brief Virtual destructor, so that a derived reader is destroyed
  /// correctly through a pointer to Reader
  virtual ~Reader() = default;

  /// @brief Reads the input file path and returns the data object
  /// @param path Path to the input file
  /// @return The signal T read from the file,
  /// with values normalized according to the convention of T
  /// @throws std::runtime_error If the file is missing or corrupted
  virtual T Read(const std::filesystem::path& path) const = 0;
};
}  // namespace signal_processing

#endif  // PCSC_PROJECT_IO_READER_H_
