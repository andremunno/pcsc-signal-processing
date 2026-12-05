/// @file
/// @brief Writer for PGM image files.

#ifndef PCSC_PROJECT_IO_PGM_WRITER_H_
#define PCSC_PROJECT_IO_PGM_WRITER_H_

#include <filesystem>

#include "data/image.h"
#include "io/writer.h"

namespace signal_processing {
/// @brief Writes a single-channel Image to a binary PGM file (P5)
///
/// The value 0 is written as black (0) and 1 as white (max_value); values
/// outside [0, 1], which filtering can produce, are handled by the policy.
/// Each pixel is stored with 1 byte if max_value < 256, otherwise 2 bytes
/// with the most significant byte first.
/// @tparam T Sample type of the image to write
/// @see https://netpbm.sourceforge.net/doc/pgm.html
template <std::floating_point T = double>
class PgmWriter final : public Writer<Image<T>> {
 public:
  /// @brief Creates a writer with the given policy and maximum gray value
  /// @param policy How values outside [0, 1] are handled
  /// @param max_value Maximum gray value written in the header
  /// @throws std::invalid_argument If max_value is not in [1, 65535]
  explicit PgmWriter(OutOfRangePolicy policy = OutOfRangePolicy::kClamp,
                     int max_value = 255);

  /// @brief Writes the image to path as a binary PGM file
  /// @param signal Single-channel image to write
  /// @param path Path of the output file
  /// @throws std::invalid_argument If the image does not have exactly one
  ///         channel or contains NaN or infinite values
  /// @throws std::runtime_error If the file cannot be created or written
  void Write(const Image<T>& signal,
             const std::filesystem::path& path) const override;

 private:
  OutOfRangePolicy policy_;  ///< Handling of values outside [0, 1]
  int max_value_;            ///< Maximum gray value, in [1, 65535]
};

}  // namespace signal_processing

#endif  // PCSC_PROJECT_IO_PGM_WRITER_H_
