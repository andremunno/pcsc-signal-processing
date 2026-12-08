/// @file
/// @brief Small helpers shared by the tests: building Data from values and
/// naming temporary files

#ifndef PCSC_PROJECT_TESTS_TEST_HELPERS_H_
#define PCSC_PROJECT_TESTS_TEST_HELPERS_H_

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <string>
#include <vector>

#include "data/data.h"

namespace signal_processing::test_helpers {

/// @brief Builds a 1D Data holding @p values
/// @param values Values, in order
/// @return Data of shape {values.size()}
inline Data<double, 1> MakeData1D(const std::vector<double>& values) {
  Data<double, 1> data({values.size()});
  std::copy(values.begin(), values.end(), data.begin());
  return data;
}

/// @brief Builds a 2D Data holding @p values in row major order
/// @param rows,cols Shape of the result
/// @param values rows * cols values, row after row
/// @return Data of shape {rows, cols}
inline Data<double, 2> MakeData2D(std::size_t rows, std::size_t cols,
                                  const std::vector<double>& values) {
  Data<double, 2> data({rows, cols});
  EXPECT_EQ(values.size(), rows * cols) << "wrong number of values";
  std::copy(values.begin(), values.end(), data.begin());
  return data;
}

/// @brief Path of a file in the temporary directory of GoogleTest
/// @param name File name, unique within the test suite
/// @return Absolute path (the file is not created)
inline std::filesystem::path TempFile(const std::string& name) {
  return std::filesystem::path(::testing::TempDir()) / ("pcsc_" + name);
}

}  // namespace signal_processing::test_helpers

#endif  // PCSC_PROJECT_TESTS_TEST_HELPERS_H_
