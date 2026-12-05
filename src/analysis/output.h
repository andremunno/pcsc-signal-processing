//
// Created by Georges on 12/3/2026.
//

#ifndef PCSC_PROJECT_ANALYSIS_OUTPUT_H_
#define PCSC_PROJECT_ANALYSIS_OUTPUT_H_

#include <span>

#include "data/series.h"

namespace signal_processing {
class Output {
 public:
  virtual ~Output() = default;

  /// @brief Shows the series, each one in its own subplot
  /// @param series Series to show, e.g. one per channel of a signal
  /// @throws std::invalid_argument If series is empty
  virtual void Show(std::span<const Series> series) const = 0;
};
}  // namespace signal_processing

#endif  // PCSC_PROJECT_ANALYSIS_OUTPUT_H_
