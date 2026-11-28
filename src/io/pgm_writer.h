/// @file
/// @brief Writer for PGM image files.

#ifndef PCSC_PROJECT_IO_PGM_WRITER_H_
#define PCSC_PROJECT_IO_PGM_WRITER_H_

#include <filesystem>

#include "data/image.h"
#include "io/writer.h"

namespace signal_processing {
template <std::floating_point T = double>
class PgmWriter final : public Writer<Image<T>> {
 public:
  explicit PgmWriter(OutOfRangePolicy policy = OutOfRangePolicy::kClamp,
                     int max_value = 255);
  void Write(const Image<T>& signal,
             const std::filesystem::path& path) const override;

 private:
  OutOfRangePolicy policy_;
  int max_value_;
};

}  // namespace signal_processing

#endif  // PCSC_PROJECT_IO_PGM_WRITER_H_
