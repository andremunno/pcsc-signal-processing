/// @file
/// @brief SignalType concept: what a type needs to be used as a signal

#ifndef PCSC_PROJECT_DATA_SIGNAL_TYPE_H_
#define PCSC_PROJECT_DATA_SIGNAL_TYPE_H_

#include <concepts>

#include "data/signal.h"

namespace signal_processing {
/// @brief Satisfied by the types derived from Signal (Image and Sound)
///
/// S must declare its sample type (S::SampleType) and its number of
/// dimensions (S::kDimension), as Signal does, and derive publicly from the
/// matching Signal<S::SampleType, S::kDimension>. Any future signal derived
/// from Signal satisfies it without changing this file. Used to constrain
/// templates such as Pipeline, Reader and Writer, so that passing another type
/// fails at compile time with a clear message (and not deep inside them).
///
/// @tparam S Type to check
template <typename S>
concept SignalType =
    std::derived_from<S, Signal<typename S::SampleType, S::kDimension>>;

}  // namespace signal_processing

#endif  // PCSC_PROJECT_DATA_SIGNAL_TYPE_H_
