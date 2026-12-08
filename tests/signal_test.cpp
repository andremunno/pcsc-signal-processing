/// @file
/// @brief Tests of Signal, Image and Sound: the checks done by the constructors

#include "data/signal.h"

#include <gtest/gtest.h>

#include <stdexcept>
#include <vector>

#include "data/data.h"
#include "data/image.h"
#include "data/sound.h"

namespace signal_processing {
namespace {

TEST(SignalTest, KeepsItsChannels) {
  const Image<double> image({Data<double, 2>({2, 3}), Data<double, 2>({2, 3})});
  EXPECT_EQ(image.num_channels(), 2u);
  EXPECT_EQ(image.channel(1).shape()[1], 3u);
}

TEST(SignalTest, RejectsNoChannel) {
  EXPECT_THROW(Image<double>(std::vector<Data<double, 2>>{}),
               std::invalid_argument);
}

TEST(SignalTest, RejectsChannelsOfDifferentShapes) {
  std::vector<Data<double, 2>> channels;
  channels.emplace_back(std::array<std::size_t, 2>{2, 3});
  channels.emplace_back(std::array<std::size_t, 2>{3, 2});
  EXPECT_THROW(Image<double>(std::move(channels)), std::invalid_argument);
}

TEST(SoundTest, KeepsItsSampleRate) {
  const Sound<double> sound({Data<double, 1>({10})}, 16000);
  EXPECT_EQ(sound.sample_rate(), 16000);
}

TEST(SoundTest, RejectsANonPositiveSampleRate) {
  EXPECT_THROW(Sound<double>({Data<double, 1>({10})}, 0),
               std::invalid_argument);
  EXPECT_THROW(Sound<double>({Data<double, 1>({10})}, -44100),
               std::invalid_argument);
}

}  // namespace
}  // namespace signal_processing
