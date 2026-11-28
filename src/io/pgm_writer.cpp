/// @file
/// @brief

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

void WriteHeader(std::ostream& output, std::size_t height, std::size_t width,
                 int max_value) {
  output << "P5\n" << width << ' ' << height << '\n' << max_value << '\n';
}

template <std::floating_point T>
std::vector<unsigned char> EncodePixels(std::span<const T> values,
                                        OutOfRangePolicy policy,
                                        int max_value) {
  if (values.empty()) {
    return {};
  }
  const bool all_finite =
      std::all_of(values.begin(), values.end(),
                  [](T value) { return std::isfinite(value); });
  if (!all_finite) {
    throw std::invalid_argument(
        "Cannot write a PGM with NaN or infinite values");
  }

  T offset = T{0};
  T scale = T{1};
  switch (policy) {
    case OutOfRangePolicy::kClamp:
      break;
    case OutOfRangePolicy::kRescale: {
      const auto [min_it, max_it] =
          std::minmax_element(values.begin(), values.end());
      const T range = *max_it - *min_it;
      offset = *min_it;

      if (range > T{0}) {
        scale = T{1} / range;
      } else {
        scale = T{0};
      }
      break;
    }
  }

  std::size_t bytes_per_pixel = 1;
  if (max_value >= 256) {
    bytes_per_pixel = 2;
  }
  std::vector<unsigned char> bytes(values.size() * bytes_per_pixel);
  for (std::size_t k = 0; k < values.size(); ++k) {
    const T normalized =
        std::clamp((values[k] - offset) * scale, T{0}, T{1});
    const long quantized = std::lround(normalized * max_value);
    if (bytes_per_pixel == 1) {
      bytes[k] = static_cast<unsigned char>(quantized);
    } else {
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
    throw std::invalid_argument(
        "PGM supports only single-channel (grayscale) images, got " +
        std::to_string(signal.num_channels()) + " channels");
  }
  const Data<T, 2>& channel = signal.channel(0);
  const auto [height, width] = channel.shape();

  const std::vector<unsigned char> bytes =
      EncodePixels(channel.values(), policy_, max_value_);

  std::ofstream output(path, std::ios::binary);
  if (!output.is_open()) {
    throw std::runtime_error("Could not open file for writing: " +
                             path.string());
  }
  WriteHeader(output, height, width, max_value_);
  output.write(reinterpret_cast<const char*>(bytes.data()),
               static_cast<std::streamsize>(bytes.size()));
  if (!output) {
    throw std::runtime_error("Could not write PGM file: " + path.string());
  }
}

template class PgmWriter<float>;
template class PgmWriter<double>;
}  // namespace signal_processing