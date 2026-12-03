/// @file
/// @brief Abstract interface for the writer.
///

#ifndef PCSC_PROJECT_IO_WRITER_H_
#define PCSC_PROJECT_IO_WRITER_H_

#include <filesystem>

#include "data/signal_type.h"

namespace signal_processing {
/// @brief Encodes the policy to use in case of out of range values in the
/// signal
enum class OutOfRangePolicy {
  kClamp,    ///< Replaces values above or below the admissible range with the
             ///< maximum or minimum value admitted
  kRescale,  ///< Rescales all the values starting from the range observed in
             ///< the signal
};

/// @brief An interface to write a signal to a file path
///
/// @tparam S Type of the signal, e.g. Image or Sound
template <SignalType S>
class Writer {
 public:
  /// @brief Virtual destructor, so that a derived writer is destroyed
  /// correctly through a pointer to Writer
  virtual ~Writer() = default;

  /// @brief Writes the output signal to a file path
  /// @param signal The signal to write to the file
  /// @param path Path for the output signal
  /// @note Values in the normalized range of S are mapped to the full range
  ///       of the file format. Values outside that range are handled
  ///       according to the policy of the concrete writer (e.g. clamping
  ///       or rescaling).
  /// @throws std::runtime_error If the file at path cannot be created
  ///         or written (e.g. missing directory, no permission)
  virtual void Write(const S& signal,
                     const std::filesystem::path& path) const = 0;
};
}  // namespace signal_processing

#endif  // PCSC_PROJECT_IO_WRITER_H_
