/// @file
/// @brief Tests of Data: shape, row major storage, strides, lines

#include "data/data.h"

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <numeric>
#include <span>
#include <vector>

namespace signal_processing {
namespace {

// 3 x 4 image holding 0, 1, ..., 11 in row major order:
//   0  1  2  3
//   4  5  6  7
//   8  9 10 11
Data<double, 2> CountingImage() {
  Data<double, 2> data({3, 4});
  std::iota(data.begin(), data.end(), 0.0);
  return data;
}

TEST(DataTest, NewDataHasTheShapeAndIsZero) {
  const Data<double, 3> data({2, 3, 4});
  EXPECT_EQ(data.shape(), (std::array<std::size_t, 3>{2, 3, 4}));
  EXPECT_EQ(data.size(), 24u);
  for (const double value : data.values()) {
    EXPECT_EQ(value, 0.0);
  }
}

TEST(DataTest, ValuesAreStoredInRowMajorOrder) {
  const Data<double, 2> data = CountingImage();
  // (row, col) is at position row * 4 + col of the flat vector
  EXPECT_EQ(data({0, 0}), 0.0);
  EXPECT_EQ(data({0, 3}), 3.0);
  EXPECT_EQ(data({1, 2}), 6.0);
  EXPECT_EQ(data({2, 3}), 11.0);
}

TEST(DataTest, StrideIsTheProductOfTheFollowingSizes) {
  const Data<double, 3> data({2, 3, 4});
  EXPECT_EQ(data.Stride(0), 12u);  // 3 * 4
  EXPECT_EQ(data.Stride(1), 4u);
  EXPECT_EQ(data.Stride(2), 1u);   // the last axis is contiguous
}

TEST(DataTest, MultiIndexIsTheInverseOfTheFlatPosition) {
  Data<double, 3> data({2, 3, 4});
  std::iota(data.begin(), data.end(), 0.0);
  for (std::size_t flat = 0; flat < data.size(); ++flat) {
    const std::array<std::size_t, 3> index = data.MultiIndex(flat);
    EXPECT_EQ(data(index), static_cast<double>(flat));
  }
}

TEST(DataTest, LineIsAViewOfOneRow) {
  Data<double, 2> data = CountingImage();
  const std::span<double> row = data.Line({1});
  ASSERT_EQ(row.size(), 4u);
  EXPECT_EQ(row[0], 4.0);
  EXPECT_EQ(row[3], 7.0);
  // A view, not a copy: writing through it changes the data
  row[0] = -1.0;
  EXPECT_EQ(data({1, 0}), -1.0);
}

// Collects every line passed by ForEachLine, in the order of the calls
std::vector<std::vector<double>> CollectLines(Data<double, 2>& data,
                                              std::size_t axis) {
  std::vector<std::vector<double>> lines;
  data.ForEachLine(axis, [&lines](std::span<double> line) {
    lines.emplace_back(line.begin(), line.end());
  });
  return lines;
}

TEST(DataTest, ForEachLineAlongTheLastAxisGivesTheRows) {
  Data<double, 2> data = CountingImage();
  const std::vector<std::vector<double>> expected = {
      {0, 1, 2, 3}, {4, 5, 6, 7}, {8, 9, 10, 11}};
  EXPECT_EQ(CollectLines(data, 1), expected);
}

TEST(DataTest, ForEachLineAlongTheFirstAxisGivesTheColumns) {
  Data<double, 2> data = CountingImage();
  const std::vector<std::vector<double>> expected = {
      {0, 4, 8}, {1, 5, 9}, {2, 6, 10}, {3, 7, 11}};
  EXPECT_EQ(CollectLines(data, 0), expected);
}

TEST(DataTest, ForEachLineWritesTheLinesBack) {
  Data<double, 2> data = CountingImage();
  // Reversing every column flips the image upside down
  data.ForEachLine(0, [](std::span<double> line) {
    std::reverse(line.begin(), line.end());
  });
  EXPECT_EQ(data({0, 0}), 8.0);
  EXPECT_EQ(data({2, 0}), 0.0);
  EXPECT_EQ(data({0, 3}), 11.0);
  EXPECT_EQ(data({1, 1}), 5.0);  // the middle row does not move
}

TEST(DataTest, ForEachLineAlongTheMiddleAxisOf3DData) {
  // 2 x 3 x 4: along axis 1 the lines have 3 entries, 4 apart in memory, and
  // there are 2 * 4 = 8 of them (one per block of 12 and offset 0..3)
  Data<double, 3> data({2, 3, 4});
  std::iota(data.begin(), data.end(), 0.0);
  std::vector<std::vector<double>> lines;
  data.ForEachLine(1, [&lines](std::span<double> line) {
    lines.emplace_back(line.begin(), line.end());
  });
  ASSERT_EQ(lines.size(), 8u);
  EXPECT_EQ(lines[0], (std::vector<double>{0, 4, 8}));
  EXPECT_EQ(lines[3], (std::vector<double>{3, 7, 11}));
  EXPECT_EQ(lines[4], (std::vector<double>{12, 16, 20}));  // second block
  EXPECT_EQ(lines[7], (std::vector<double>{15, 19, 23}));
}

}  // namespace
}  // namespace signal_processing
