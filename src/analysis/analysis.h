//
// Created by Georges on 12/3/2026.
//

#ifndef PCSC_PROJECT_ANALYSIS_ANALYSIS_H_
#define PCSC_PROJECT_ANALYSIS_ANALYSIS_H_

#include <concepts>
#include <span>

#include "data/series.h"

namespace signal_processing {
template <std::floating_point T>
class Analysis {
 public:
  virtual ~Analysis() = default;
  virtual Series Compute(std::span<const T> values) const = 0;
};
}  // namespace signal_processing

#endif  // PCSC_PROJECT_ANALYSIS_ANALYSIS_H_
