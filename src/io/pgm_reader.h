/// @file
/// @brief Reader for PGM image files.

#ifndef PCSC_PROJECT_IO_PGM_READER_H_
#define PCSC_PROJECT_IO_PGM_READER_H_

#include <filesystem>

#include "data/image.h"
#include "io/reader.h"

namespace signal_processing {
template <std::floating_point T = double>
class PgmReader final : public Reader<Image<T>> {
 public:
  Image<T> Read(const std::filesystem::path& path) const override;
};

}  // namespace signal_processing

#endif  // PCSC_PROJECT_IO_PGM_READER_H_
