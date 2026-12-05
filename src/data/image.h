/// @file
/// @brief Image: a two dimensional signal

#ifndef PCSC_PROJECT_DATA_IMAGE_H_
#define PCSC_PROJECT_DATA_IMAGE_H_

#include <concepts>
#include <utility>
#include <vector>

#include "data/signal.h"

namespace signal_processing {
/// @brief two dimensional signal holding one or more image channels
///
/// Each channel is a Data of shape {height, width}. A greyscale image has 1
/// channel. Values are normalized to [0,1] by the readers.l
///
/// @tparam T Sample Type (float or double)
template <std::floating_point T = double>
class Image : public Signal<T, 2> {
 public:
  /// @brief creates an image from its channels
  /// @param channels Channels of the image, all with the same shape, taken over
  /// by the image (with the std::move).
  /// @throws std::invalid_argument If @p channels is empty or the channels have
  /// different shapes (checked by the Signal).
  explicit Image(std::vector<Data<T, 2>> channels)
      : Signal<T, 2>(std::move(channels)) {}
};

}  // namespace signal_processing

#endif  // PCSC_PROJECT_DATA_IMAGE_H_
