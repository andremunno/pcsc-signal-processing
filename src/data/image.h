//
// Created by Georges on 11/23/2026.
//

#ifndef PCSC_PROJECT_DATA_IMAGE_H_
#define PCSC_PROJECT_DATA_IMAGE_H_

#include <concepts>
#include <utility>
#include <vector>

#include "data/signal.h"

namespace signal_processing {
template<std::floating_point T = double>
class Image : public Signal<T, 2> {
 public:
  explicit Image(std::vector<Data<T, 2>> channels)
      : Signal<T, 2>(std::move(channels)) {}
};

}  // namespace signal_processing

#endif  // PCSC_PROJECT_DATA_IMAGE_H_
