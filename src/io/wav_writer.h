/// @file
/// @brief Writer for WAV sound files.

#ifndef PCSC_PROJECT_IO_WAV_WRITER_H_
#define PCSC_PROJECT_IO_WAV_WRITER_H_

#include <filesystem>

#include "data/sound.h"
#include "io/writer.h"

namespace signal_processing {
template <std::floating_point T = double>
class WavWriter final : public Writer<Sound<T>> {
 public:
  explicit WavWriter(OutOfRangePolicy policy = OutOfRangePolicy::kClamp,
                     int bits_per_sample = 16);
  void Write(const Sound<T>& signal,
             const std::filesystem::path& path) const override;

 private:
  OutOfRangePolicy policy_;
  int bits_per_sample_;
};

}  // namespace signal_processing

#endif  // PCSC_PROJECT_IO_WAV_WRITER_H_