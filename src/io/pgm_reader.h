/// @file
/// @brief Reader for PGM image files.

#ifndef PCSC_PROJECT_IO_PGM_READER_H_
#define PCSC_PROJECT_IO_PGM_READER_H_

#include <filesystem>

#include "data/image.h"
#include "io/reader.h"

namespace signal_processing {
/// @brief Reads a PGM image (ASCII P2 or binary P5) into an Image
///
/// @tparam T Sample type of the returned image (default double)
template <std::floating_point T = double>
class PgmReader final : public Reader<Image<T>> {
 public:
  /// @brief Reads a PGM file (P2 or P5) and normalizes it to [0, 1]
  /// @param path Path to the .pgm file
  /// @return Single-channel image with pixel values divided by the max value
  ///         of the header, so in [0, 1]
  /// @throws std::runtime_error If the file cannot be opened, the header is
  ///         invalid, a pixel exceeds the max value or the data is truncated
  Image<T> Read(const std::filesystem::path& path) const override;
};

/// @brief Reads only the header of a PGM file and returns its max value
///
/// Used to write the output with the same bit depth as the input
/// (max_value = auto in the configuration).
/// @param path Path to the .pgm file
/// @return The maximum gray value declared in the header, in [1, 65535]
/// @throws std::runtime_error If the file cannot be opened or the header is
///         invalid
int ReadPgmMaxValue(const std::filesystem::path& path);

}  // namespace signal_processing

#endif  // PCSC_PROJECT_IO_PGM_READER_H_
