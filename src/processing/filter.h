/// @file
/// @brief Filter: abstract base of every operation that modifies a signal

#ifndef PCSC_PROJECT_PROCESSING_FILTER_H_
#define PCSC_PROJECT_PROCESSING_FILTER_H_
#include <concepts>
#include <cstddef>

#include "data/data.h"
#include "data/signal.h"

namespace signal_processing {

/// @brief Operation that modifies a signal in place, channel by channel
///
/// Template Method: Apply runs the same filter on every channel, and the
/// subclasses only say how one channel is filtered (ApplyToChannel). The
/// channels are filtered independently, so a stereo sound keeps its left and
/// right channels separate.
///
/// @tparam T Sample type (float or double)
/// @tparam N Number of dimensions of a channel (1 for sounds, 2 for images)
template <std::floating_point T, std::size_t N>
class Filter {
 public:
  virtual ~Filter() = default;

  /// @brief Filters every channel of @p signal, in place
  /// @param signal Signal to modify (no copy is made)
  void Apply(Signal<T, N>& signal) const {
    for (std::size_t i = 0; i < signal.num_channels(); ++i) {
      ApplyToChannel(signal.channel(i));
    }
  }

 protected:
  /// @brief Filters one channel, in place
  /// @param channel Channel to modify
  virtual void ApplyToChannel(Data<T, N>& channel) const = 0;
};

}  // namespace signal_processing

#endif  // PCSC_PROJECT_PROCESSING_FILTER_H_
