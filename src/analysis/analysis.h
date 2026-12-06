/// @file
/// @brief Analysis: interface for anything that turns a signal into plots.

#ifndef PCSC_PROJECT_ANALYSIS_ANALYSIS_H_
#define PCSC_PROJECT_ANALYSIS_ANALYSIS_H_

#include <concepts>
#include <cstddef>
#include <vector>

#include "analysis/plot.h"
#include "data/signal.h"

namespace signal_processing {
/// @brief Interface of every analysis: a signal in, one Plot per channel out.
///
/// Analyze() is written once here and loops over the channels; each concrete
/// analysis only implements ComputeChannel() for a single channel (Template
/// Method, like Filter::Apply / ApplyToChannel). The Pipeline holds a
/// std::unique_ptr<Analysis<T, N>> and calls Analyze() without knowing which
/// analysis it is, so new analysis are added by deriving from this class,
/// without changing the Pipeline.
///
/// @tparam T Sample type of the analysed values (float or double)
/// @tparam N Number of dimensions of each channel (2 for images, 1 for sound).
template <std::floating_point T, std::size_t N>
class Analysis {
 public:
  /// @brief Virtual destructor, so that a derived analysis is destroyed
  /// correctly through a pointer to Analysis
  virtual ~Analysis() = default;

  /// @brief Analyses every channel of a signal
  ///
  /// Not virtual: the loop over the channels is the same for every analysis.
  /// @param signal Signal to analyse (read only, and not copied)
  /// @return One Plot per channel, in channel order
  std::vector<Plot> Analyze(const Signal<T, N>& signal) const {
    std::vector<Plot> plots;
    plots.reserve(signal.num_channels());
    for (std::size_t i = 0; i < signal.num_channels(); ++i) {
      plots.push_back(ComputeChannel(signal.channel(i)));
    }
    return plots;
  }

 protected:
  /// @brief Analyses one channel. It is implemented by each subclass.
  /// @param channel Channel to analyse, with its shape (read only, and not
  /// copied)
  /// @return The picture for this channel
  virtual Plot ComputeChannel(const Data<T, N>& channel) const = 0;
};
}  // namespace signal_processing

#endif  // PCSC_PROJECT_ANALYSIS_ANALYSIS_H_