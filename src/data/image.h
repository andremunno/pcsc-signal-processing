//
// Created by Georges on 11/23/2026.
//

#ifndef PCSC_PROJECT_IMAGE_H
#define PCSC_PROJECT_IMAGE_H
#include <utility>
#include <vector>

#include "data/signal.h"

namespace signal_processing {
class Image : public Signal<2> {
 public:
  explicit Image(std::vector<Data<double, 2>> channels)
      : Signal<2>(std::move(channels)) {}
};

}  // namespace signal_processing

#endif  // PCSC_PROJECT_IMAGE_H
