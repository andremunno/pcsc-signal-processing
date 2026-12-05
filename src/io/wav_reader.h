/// @file
/// @brief Reader for WAV sound files.

#ifndef PCSC_PROJECT_IO_WAV_READER_H_
#define PCSC_PROJECT_IO_WAV_READER_H_

#include <filesystem>

#include "data/sound.h"
#include "io/reader.h"

namespace signal_processing {
/// @brief Reads a WAV file into a Sound, using the dr_wav library
///
/// The samples are decoded by dr_wav as floating point values in [-1, 1].
/// The interleaved frames of the file are separated, so that each channel of
/// the file becomes one channel of the Sound; the sample rate is kept.
/// @tparam T Sample type of the returned sound
/// @see https://github.com/mackron/dr_libs
template <std::floating_point T = double>
class WavReader final : public Reader<Sound<T>> {
 public:
  /// @brief Reads a WAV file and returns its samples in [-1, 1]
  /// @param path Path to the .wav file
  /// @return Sound with one channel per channel of the file and the sample
  ///         rate of the file
  /// @throws std::runtime_error If the file cannot be opened or decoded
  Sound<T> Read(const std::filesystem::path& path) const override;
};

}  // namespace signal_processing

#endif  // PCSC_PROJECT_IO_WAV_READER_H_
