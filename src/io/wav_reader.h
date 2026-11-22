/// @file
/// @brief Reader for WAV sound files.

#ifndef PCSC_PROJECT_IO_WAV_READER_H_
#define PCSC_PROJECT_IO_WAV_READER_H_

#include <filesystem>

#include "data/sound.h"
#include "io/reader.h"

namespace signal_processing {
class WavReader final : public Reader<Sound> {
 public:
  Sound Read(const std::filesystem::path& path) const override;
};

}  // namespace signal_processing

#endif  // PCSC_PROJECT_IO_WAV_READER_H
