///@file
///@brief

#include "io/wav_reader.h"

#include <cstddef>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#define DR_WAV_IMPLEMENTATION
#include "dr_wav.h"

#include "data/sound.h"

namespace signal_processing {

namespace {
struct DrWavFree {
  void operator()(float* samples) const { drwav_free(samples, nullptr); }
};
}  // namespace

template <std::floating_point T>
Sound<T> WavReader<T>::Read(const std::filesystem::path& path) const {
  unsigned int num_channels = 0;
  unsigned int sample_rate = 0;
  drwav_uint64 frame_count = 0;

  std::unique_ptr<float, DrWavFree> samples(
      drwav_open_file_and_read_pcm_frames_f32(path.string().c_str(),
                                              &num_channels, &sample_rate,
                                              &frame_count, nullptr));

  if (samples == nullptr) {
    throw std::runtime_error("Could not read WAV file: " + path.string());
  }

  std::vector<Data<T, 1>> channels;
  channels.reserve(num_channels);
  const std::size_t num_frames = static_cast<std::size_t>(frame_count);
  for (unsigned int c = 0; c < num_channels; ++c) {
    channels.push_back(Data<T, 1>({num_frames}));
  }
  for (std::size_t k = 0; k < num_frames; ++k) {
    for (unsigned int c = 0; c < num_channels; ++c) {
      channels[c]({k}) = samples.get()[k * num_channels + c];
    }
  }

  return Sound<T>(std::move(channels), static_cast<int>(sample_rate));
}

template class WavReader<float>;
template class WavReader<double>;
}  // namespace signal_processing