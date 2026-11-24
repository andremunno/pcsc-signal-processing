//
// Created by Georges on 11/23/2026.
//

#ifndef PCSC_PROJECT_IMAGE_H
#define PCSC_PROJECT_IMAGE_H
#include <utility>
#include <vector>

#include "signal.h"

namespace signal_processing {
class Image : public signal<2> {
 public:
  explicit Image(std::vector<data<double, 2>> channels)
      : signal<2>(std::move(channels)) {}
};

}  // namespace signal_processing

#endif  // PCSC_PROJECT_IMAGE_H
