/// @file
/// @brief Implementation of PgmWriter: encodes the pixels on 1 or 2 bytes and
/// writes a binary (P5) PGM file

#include "io/pgm_writer.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <ostream>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

namespace signal_processing {

namespace {

// Writes the header of a binary (P5) PGM file
void WriteHeader(std::ostream& output, std::size_t height, std::size_t width,
                 int max_value) {
  output << "P5\n" << width << ' ' << height << '\n' << max_value << '\n';
}

// Maps the values to [0, max_value] according to the policy and encodes them
// as bytes (1 per pixel, or 2 if max_value >= 256)
template <std::floating_point T>
std::vector<unsigned char> EncodePixels(std::span<const T> values,
                                        OutOfRangePolicy policy,
                                        int max_value) {
  if (values.empty()) {
    return {};
  }
  // NaN or infinite values cannot be encoded
  const bool all_finite =
      std::all_of(values.begin(), values.end(),
                  [](T value) { return std::isfinite(value); });
  if (!all_finite) {
    throw std::invalid_argument(
        "Cannot write a PGM with NaN or infinite values");
  }

  // Offset and scale that map the values to [0, 1] according to the policy
  T offset = T{0};
  T scale = T{1};
  switch (policy) {
    case OutOfRangePolicy::kClamp:
      break;
    case OutOfRangePolicy::kRescale: {
      // Find minimum and maximum value
      const auto [min_it, max_it] =
          std::minmax_element(values.begin(), values.end());
      const T range = *max_it - *min_it;
      // A constant image has no range to stretch: keep its values (as kClamp)
      if (range > T{0}) {
        scale = T{1} / range;
        offset = *min_it;
      }
      break;
    }
  }

  std::size_t bytes_per_pixel = 1;
  // If max_value >= 256, then we need two bytes to encode all the pixels
  if (max_value >= 256) {
    bytes_per_pixel = 2;
  }

  // Create a buffer for the bytes of length values.size() * bytes_per_pixel
  std::vector<unsigned char> bytes(values.size() * bytes_per_pixel);

  for (std::size_t k = 0; k < values.size(); ++k) {
    // Map to [0, 1] and clip what is still outside
    const T normalized = std::clamp((values[k] - offset) * scale, T{0}, T{1});
    // Quantize to an integer gray level in [0, max_value]
    const long quantized = std::lround(normalized * max_value);

    // PGM spec: 1 byte per pixel if max_value < 256, otherwise 2 bytes, most
    // significant first. Same encoding as PUTPPMSAMPLE in libjpeg-turbo:
    // https://sources.debian.org/src/libjpeg-turbo/1%3A2.1.5-2/wrppm.c
    if (bytes_per_pixel == 1) {
      bytes[k] = static_cast<unsigned char>(quantized);
    } else {
      // High byte (bits 8-15), then low byte (bits 0-7)
      bytes[2 * k] = static_cast<unsigned char>(quantized >> 8);
      bytes[2 * k + 1] = static_cast<unsigned char>(quantized & 0xFF);
    }
  }
  return bytes;
}

}  // namespace

template <std::floating_point T>
PgmWriter<T>::PgmWriter(OutOfRangePolicy policy, int max_value)
    : policy_(policy), max_value_(max_value) {
  if (max_value < 1 || max_value > 65535) {
    throw std::invalid_argument("PGM max_value must be in [1, 65535], got " +
                                std::to_string(max_value));
  }
}

template <std::floating_point T>
void PgmWriter<T>::Write(const Image<T>& signal,
                         const std::filesystem::path& path) const {
  if (signal.num_channels() != 1) {
    // PGM stores grayscale images only
    throw std::invalid_argument(
        "PGM supports only single-channel (grayscale) images, got " +
        std::to_string(signal.num_channels()) + " channels");
  }
  const Data<T, 2>& channel = signal.channel(0);

  // Gets height and width of the image from channel's shape
  const auto [height, width] = channel.shape();

  // Encodes pixels into bytes, following the policy chosen
  const std::vector<unsigned char> bytes =
      EncodePixels(channel.values(), policy_, max_value_);

  std::ofstream output(path, std::ios::binary);
  if (!output.is_open()) {
    throw std::runtime_error("Could not open file for writing: " +
                             path.string());
  }
  // Write the header in the PGM file
  WriteHeader(output, height, width, max_value_);

  // Write the pixels as raw bytes. write() takes a const char*, and
  // reinterpret_cast is needed because unsigned char* and char* are unrelated
  // pointer types (static_cast cannot convert between them)
  output.write(reinterpret_cast<const char*>(bytes.data()),
               static_cast<std::streamsize>(bytes.size()));
  if (!output) {
    throw std::runtime_error("Could not write PGM file: " + path.string());
  }
}

// Explicit instantiation: the template code is generated here for float and
// double only
template class PgmWriter<float>;
template class PgmWriter<double>;
}  // namespace signal_processing
