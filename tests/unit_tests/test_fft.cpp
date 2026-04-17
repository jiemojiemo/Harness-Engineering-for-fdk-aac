#include <array>

#include <gtest/gtest.h>

#include "fft.h"

namespace {

struct FftCase {
  int length;
  int scaleIncrement;
};

constexpr FftCase kSupportedFftCases[] = {
    {2, 1},   {3, 1},   {4, 1},   {5, 1},   {6, 4},   {8, 2},   {10, 5},
    {12, 3},  {15, 3},  {16, 3},  {20, 4},  {24, 6},  {32, 4},  {48, 6},
    {60, 6},  {64, 5},  {80, 6},  {96, 7},  {120, 7}, {128, 6}, {192, 8},
    {240, 8}, {256, 7}, {384, 9}, {480, 9}, {512, 8},
};

class FftZeroInputTest : public testing::TestWithParam<FftCase> {};

TEST_P(FftZeroInputTest, PreservesZeroSpectrumAndUpdatesScaleFactor) {
  alignas(16) std::array<FIXP_DBL, 1024> input = {};
  const FftCase testCase = GetParam();
  int scaleFactor = 7;

  fft(testCase.length, input.data(), &scaleFactor);

  EXPECT_EQ(scaleFactor, 7 + testCase.scaleIncrement);
  for (int i = 0; i < testCase.length * 2; ++i) {
    EXPECT_EQ(input[static_cast<std::size_t>(i)], 0) << "index=" << i;
  }
}

INSTANTIATE_TEST_SUITE_P(
    SupportedLengths, FftZeroInputTest, testing::ValuesIn(kSupportedFftCases),
    [](const testing::TestParamInfo<FftCase>& info) {
      return "Length" + std::to_string(info.param.length);
    });

TEST(FftTest, LeavesUnsupportedLengthUnchangedWhenAssertionsAreDisabled) {
  alignas(16) std::array<FIXP_DBL, 1024> input = {};
  int scaleFactor = 5;

  fft(7, input.data(), &scaleFactor);

  EXPECT_EQ(scaleFactor, 5);
  for (int i = 0; i < 14; ++i) {
    EXPECT_EQ(input[static_cast<std::size_t>(i)], 0) << "index=" << i;
  }
}

TEST(IfftTest, LeavesUnsupportedLengthUnchangedWhenAssertionsAreDisabled) {
  alignas(16) std::array<FIXP_DBL, 1024> input = {};
  int scaleFactor = 5;

  ifft(7, input.data(), &scaleFactor);

  EXPECT_EQ(scaleFactor, 5);
  for (int i = 0; i < 14; ++i) {
    EXPECT_EQ(input[static_cast<std::size_t>(i)], 0) << "index=" << i;
  }
}

}  // namespace
