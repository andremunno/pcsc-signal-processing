/// @file
/// @brief Writer for WAV sound files.

#ifndef PCSC_PROJECT_IO_WAV_WRITER_H_
#define PCSC_PROJECT_IO_WAV_WRITER_H_

#include <filesystem>

#include "data/sound.h"
#include "io/writer.h"

namespace signal_processing {
/// @brief Writes a Sound to a PCM WAV file, using the dr_wav library
///
/// The range [-1, 1] is mapped to the full range of signed integers of
/// bits_per_sample bits; values outside it, which filtering can produce,
/// are handled by the policy. Samples are stored little-endian, with the
/// channels interleaved frame by frame.
/// @tparam T Sample type of the sound to write
/// @see https://github.com/mackron/dr_libs
template <std::floating_point T = double>
class WavWriter final : public Writer<Sound<T>> {
 public:
  /// @brief Creates a writer with the given policy and sample resolution
  /// @param policy How values outside [-1, 1] are handled: kClamp clips
  ///        them, kRescale divides all samples by the largest absolute
  ///        value, so that the loudest sample reaches +-1
  /// @param bits_per_sample Resolution of each sample in the file
  /// @throws std::invalid_argument If bits_per_sample is not 16, 24 or 32
  explicit WavWriter(OutOfRangePolicy policy = OutOfRangePolicy::kClamp,
                     int bits_per_sample = 16);
  /// @brief Writes the sound to path as a PCM WAV file
  /// @param signal Sound to write; all channels must have the same length
  /// @param path Path of the output file
  /// @throws std::invalid_argument If the sound has no channels, a
  ///         non-positive sample rate, channels of different lengths, or
  ///         NaN or infinite samples
  /// @throws std::runtime_error If the file cannot be created or written
  void Write(const Sound<T>& signal,
             const std::filesystem::path& path) const override;

 private:
  OutOfRangePolicy policy_;  ///< Handling of values outside [-1, 1]
  int bits_per_sample_;      ///< Sample resolution: 16, 24 or 32 bits
};

}  // namespace signal_processing

#endif  // PCSC_PROJECT_IO_WAV_WRITER_H_
