//
// Created by Andrea Munno on 03/12/2026.
//

#ifndef PCSC_PROJECT_ANALYSIS_GNUPLOT_OUTPUT_H_
#define PCSC_PROJECT_ANALYSIS_GNUPLOT_OUTPUT_H_

#include <filesystem>
#include <span>

#include "analysis/output.h"
#include "data/series.h"

namespace signal_processing {
class GnuplotOutput final : public Output {
 public:
  explicit GnuplotOutput(std::filesystem::path output_file = {});
  void Show(std::span<const Series> series) const override;

 private:
  std::filesystem::path output_file_;
};

}  // namespace signal_processing

#endif  // PCSC_PROJECT_ANALYSIS_GNUPLOT_OUTPUT_H_
