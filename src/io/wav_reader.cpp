/// @file
/// @brief Implementation of WavReader, based on the dr_wav library

#include "io/wav_reader.h"

#include <cstddef>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "data/sound.h"

// Compile the dr_wav implementation in this translation unit only
#define DR_WAV_IMPLEMENTATION
#include "dr_wav.h"

namespace signal_processing {

namespace {
// Deleter for the sample buffer allocated by dr_wav. std::unique_ptr calls
// its deleter with one argument (the owned pointer), while drwav_free also
// needs the allocation callbacks: this functor adapts the two, passing
// nullptr because the buffer was allocated with the default allocator.
struct DrWavFree {
  void operator()(float* samples) const { drwav_free(samples, nullptr); }
};
}  // namespace

template <std::floating_point T>
Sound<T> WavReader<T>::Read(const std::filesystem::path& path) const {
  unsigned int num_channels = 0;
  unsigned int sample_rate = 0;
  drwav_uint64 frame_count = 0;

  // A unique_ptr with DrWavFree as deleter owns the buffer of dr_wav.
  // drwav_open_file_and_read_pcm_frames_f32 opens the path, reads all the
  // frames, converts them into float in [-1, 1], allocates a buffer with the
  // samples and returns the pointer to the first element
  std::unique_ptr<float, DrWavFree> samples(
      drwav_open_file_and_read_pcm_frames_f32(path.string().c_str(),
                                              &num_channels, &sample_rate,
                                              &frame_count, nullptr));

  if (samples == nullptr) {
    throw std::runtime_error("Could not read WAV file: " + path.string());
  }

  std::vector<Data<T, 1>> channels;

  // Reserve space for the channels: one allocation instead of growing step
  // by step
  channels.reserve(num_channels);

  // One Data<T, 1> of num_frames samples per channel
  const std::size_t num_frames = static_cast<std::size_t>(frame_count);
  for (unsigned int c = 0; c < num_channels; ++c) {
    channels.push_back(Data<T, 1>({num_frames}));
  }

  // dr_wav returns interleaved frames (L0 R0 L1 R1 ...): sample c of frame k
  // is at index k * num_channels + c
  for (std::size_t k = 0; k < num_frames; ++k) {
    for (unsigned int c = 0; c < num_channels; ++c) {
      channels[c]({k}) = samples.get()[k * num_channels + c];
    }
  }

  return Sound<T>(std::move(channels), static_cast<int>(sample_rate));
}

// Explicit instantiation: the template code is generated here for float and
// double only
template class WavReader<float>;
template class WavReader<double>;
}  // namespace signal_processing
