/// @file
/// @brief Implementation of WavWriter: encodes the samples as integer PCM
/// and writes a WAV file

#include "io/wav_writer.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

#include "data/sound.h"
#include "dr_wav.h"
#include "writer.h"

namespace signal_processing {

namespace {
// Integer PCM sizes accepted by the writer
constexpr std::array<int, 3> kValidBitsPerSample{16, 24, 32};

// Compares absolute values, to find the peak with std::max_element
template <std::floating_point T>
bool IsQuieter(T a, T b) {
  return std::abs(a) < std::abs(b);
}

// Scale applied to all samples according to the policy; kRescale divides by
// the peak absolute value, so 0 stays 0 (silence is preserved)
template <std::floating_point T>
T ComputeScale(const Sound<T>& sound, OutOfRangePolicy policy) {
  T peak = T{0};

  for (std::size_t c = 0; c < sound.num_channels(); ++c) {
    const std::span<const T> values = sound.channel(c).values();

    // NaN or infinite samples cannot be encoded
    const bool all_finite =
        std::all_of(values.begin(), values.end(),
                    [](T value) { return std::isfinite(value); });
    if (!all_finite) {
      throw std::invalid_argument(
          "Cannot write a WAV with NaN or infinite samples");
    }
    if (!values.empty()) {
      // Largest absolute value over all channels: one common scale keeps the
      // balance between channels
      const auto loudest =
          std::max_element(values.begin(), values.end(), IsQuieter<T>);
      peak = std::max(peak, std::abs(*loudest));
    }
  }

  T scale = T{1};
  switch (policy) {
    case OutOfRangePolicy::kClamp:
      break;
    case OutOfRangePolicy::kRescale:
      if (peak > 0.0) {
        scale = T{1} / peak;
      }
      break;
  }
  return scale;
}

// WAV PCM: channel-interleaved samples, little-endian (least significant
// byte first), two's complement for more than 8 bits.
// See https://www.mmsp.ece.mcgill.ca/Documents/AudioFormats/WAVE/WAVE.html
template <std::floating_point T>
std::vector<unsigned char> EncodeSamples(const Sound<T>& sound,
                                         OutOfRangePolicy policy,
                                         int bits_per_sample) {
  const T scale = ComputeScale(sound, policy);
  const std::size_t num_channels = sound.num_channels();
  const std::size_t num_frames = sound.channel(0).size();
  const std::size_t bytes_per_sample =
      static_cast<std::size_t>(bits_per_sample / 8);
  // Largest positive integer with bits_per_sample bits (e.g. 32767 for 16)
  const std::int64_t max_int = (std::int64_t{1} << (bits_per_sample - 1)) - 1;
  std::vector<unsigned char> bytes(num_frames * num_channels *
                                   bytes_per_sample);
  for (std::size_t k = 0; k < num_frames; ++k) {
    for (std::size_t c = 0; c < num_channels; ++c) {
      // Scale by the policy and clip what is still outside [-1, 1]
      const T normalized =
          std::clamp(sound.channel(c)({k}) * scale, T{-1}, T{1});
      // Quantize to a signed integer in [-max_int, max_int]. The product is
      // computed in double: a float cannot hold 2^31 - 1 (24-bit mantissa) and
      // would round it to 2^31, which overflows int32 for a 32-bit sample.
      const auto quantized = static_cast<std::int32_t>(std::lround(
          static_cast<double>(normalized) * static_cast<double>(max_int)));
      // Interleaved layout: sample c of frame k starts at byte
      // (k * num_channels + c) * bytes_per_sample
      const std::size_t first_byte_position =
          (k * num_channels + c) * bytes_per_sample;
      // Little-endian: byte b holds bits 8b to 8b+7, least significant first
      for (std::size_t b = 0; b < bytes_per_sample; ++b) {
        bytes[first_byte_position + b] =
            static_cast<unsigned char>((quantized >> (8 * b)) & 0xFF);
      }
    }
  }
  return bytes;
}
}  // namespace

template <std::floating_point T>
WavWriter<T>::WavWriter(OutOfRangePolicy policy, int bits_per_sample)
    : policy_(policy), bits_per_sample_(bits_per_sample) {
  if (std::find(kValidBitsPerSample.begin(), kValidBitsPerSample.end(),
                bits_per_sample) == kValidBitsPerSample.end()) {
    throw std::invalid_argument(
        "WAV bits_per_sample must be 16, 24 or 32, got " +
        std::to_string(bits_per_sample));
  }
}

template <std::floating_point T>
void WavWriter<T>::Write(const Sound<T>& signal,
                         const std::filesystem::path& path) const {
  if (signal.num_channels() == 0) {
    throw std::invalid_argument("Cannot write a WAV with no channels");
  }
  if (signal.sample_rate() <= 0) {
    throw std::invalid_argument("WAV sample rate must be positive, got " +
                                std::to_string(signal.sample_rate()));
  }

  const std::size_t num_frames = signal.channel(0).size();

  for (std::size_t c = 1; c < signal.num_channels(); ++c) {
    if (signal.channel(c).size() != num_frames) {
      throw std::invalid_argument(
          "Channels must have the same number of samples");
    }
  }

  const std::vector<unsigned char> bytes =
      EncodeSamples(signal, policy_, bits_per_sample_);

  // Describe the output format to dr_wav: PCM samples in a RIFF container
  drwav_data_format format;
  format.container = drwav_container_riff;
  format.format = DR_WAVE_FORMAT_PCM;
  format.channels = static_cast<drwav_uint32>(signal.num_channels());
  format.sampleRate = static_cast<drwav_uint32>(signal.sample_rate());
  format.bitsPerSample = static_cast<drwav_uint32>(bits_per_sample_);
  drwav wav;
  if (!drwav_init_file_write(&wav, path.string().c_str(), &format, nullptr)) {
    throw std::runtime_error("Could not write WAV file in " + path.string());
  }

  // Write all the encoded frames to the file. drwav_uninit is called before
  // the check, so the file is closed and its header completed in any case
  const drwav_uint64 frames_written =
      drwav_write_pcm_frames(&wav, num_frames, bytes.data());
  drwav_uninit(&wav);
  if (frames_written != num_frames) {
    throw std::runtime_error("Could not write all samples to WAV file: " +
                             path.string());
  }
}

// Explicit instantiation: the template code is generated here for float and
// double only
template class WavWriter<float>;
template class WavWriter<double>;
}  // namespace signal_processing
