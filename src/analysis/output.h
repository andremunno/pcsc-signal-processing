//
// Created by Georges on 12/3/2026.
//

#ifndef PCSC_PROJECT_ANALYSIS_OUTPUT_H_
#define PCSC_PROJECT_ANALYSIS_OUTPUT_H_

#include "data/series.h"

namespace signal_processing {
class Output {
 public:
  virtual ~Output() = default;
  virtual void Show(const Series& series) const = 0;
};
}  // namespace signal_processing

#endif  // PCSC_PROJECT_ANALYSIS_OUTPUT_H_
