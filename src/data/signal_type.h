/// @file
/// @brief SignalType concept: what a type needs to be used as a signal

#ifndef PCSC_PROJECT_DATA_SIGNAL_TYPE_H_
#define PCSC_PROJECT_DATA_SIGNAL_TYPE_H_

#include <concepts>
#include <cstddef>

namespace signal_processing {
/// @brief Satisfied by any type that exposes its channels like Signal does.
///
/// Requires a const num_channels() returning a count, and a const channel(i)
/// giving access to channel i. Image and Sound satisfy it. Used to constrain
/// templates such as Pipeline, so that passing a non signal type fails at
/// compile time with a clear message.
///
/// @tparam S Type to check
template <typename S>
concept SignalType = requires(const S& signal, std::size_t i) {
  { signal.num_channels() } -> std::convertible_to<std::size_t>;
  signal.channel(i);
};

}  // namespace signal_processing

#endif  // PCSC_PROJECT_DATA_SIGNAL_TYPE_H_
