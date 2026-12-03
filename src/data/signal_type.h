//
// Created by Andrea Munno on 03/12/2026.
//

#ifndef PCSC_PROJECT_DATA_SIGNAL_TYPE_H_
#define PCSC_PROJECT_DATA_SIGNAL_TYPE_H_

#include <concepts>
#include <cstddef>

namespace signal_processing {

template <typename S>
concept SignalType = requires(const S& signal, std::size_t i) {
  { signal.num_channels() } -> std::convertible_to<std::size_t>;
  signal.channel(i);
};

}  // namespace signal_processing

#endif  // PCSC_PROJECT_DATA_SIGNAL_TYPE_H_
