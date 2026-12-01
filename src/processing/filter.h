/// @file
/// @brief

#ifndef PCSC_PROJECT_PROCESSING_FILTER_H_
#define PCSC_PROJECT_PROCESSING_FILTER_H_
#include <concepts>
#include <cstddef>

#include "data/data.h"
#include "data/signal.h"

namespace signal_processing {
template <std::floating_point T, std::size_t N>
class Filter {
 public:
  virtual ~Filter() = default;
  void Apply(Signal<T, N>& signal) const {
    for (std::size_t i = 0; i < signal.num_channels(); ++i) {
      ApplyToChannel(signal.channel(i));
    }
  }

 protected:
  virtual void ApplyToChannel(Data<T, N>& channel) const = 0;
};

}  // namespace signal_processing

#endif  // PCSC_PROJECT_PROCESSING_FILTER_H_
