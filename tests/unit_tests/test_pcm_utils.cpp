#include <array>

#include <gtest/gtest.h>

#include "pcm_utils.h"

TEST(FDKInterleaveDblToLongTest, WritesPlanarChannelsAsInterleavedLongSamples) {
  const std::array<FIXP_DBL, 8> input = {11, 12, 13, 99, 21, 22, 23, 88};
  std::array<LONG, 6> output = {};

  FDK_interleave(input.data(), output.data(), 2, 4, 3);

  EXPECT_EQ(output, (std::array<LONG, 6>{11, 21, 12, 22, 13, 23}));
}

TEST(FDKInterleaveDblToShortTest,
     ConvertsPlanarDoublePrecisionSamplesToInterleavedShortSamples) {
  const std::array<FIXP_DBL, 8> input = {
      (FIXP_DBL)1 << 16, (FIXP_DBL)2 << 16, (FIXP_DBL)3 << 16,
      (FIXP_DBL)9 << 16, (FIXP_DBL)4 << 16, (FIXP_DBL)5 << 16,
      (FIXP_DBL)6 << 16, (FIXP_DBL)8 << 16};
  std::array<SHORT, 6> output = {};

  FDK_interleave(input.data(), output.data(), 2, 4, 3);

  EXPECT_EQ(output, (std::array<SHORT, 6>{1, 4, 2, 5, 3, 6}));
}

TEST(FDKInterleaveSglToShortTest,
     WritesPlanarSinglePrecisionSamplesAsInterleavedShortSamples) {
  const std::array<FIXP_SGL, 8> input = {11, 12, 13, 99, 21, 22, 23, 88};
  std::array<SHORT, 6> output = {};

  FDK_interleave(input.data(), output.data(), 2, 4, 3);

  EXPECT_EQ(output, (std::array<SHORT, 6>{11, 21, 12, 22, 13, 23}));
}

TEST(FDKDeinterleaveLongToShortTest,
     ConvertsInterleavedLongSamplesToPlanarShortSamples) {
  const std::array<LONG, 6> input = {
      (LONG)1 << 16, (LONG)4 << 16, (LONG)2 << 16,
      (LONG)5 << 16, (LONG)3 << 16, (LONG)6 << 16};
  std::array<SHORT, 6> output = {};

  FDK_deinterleave(input.data(), output.data(), 2, 3, 3);

  EXPECT_EQ(output, (std::array<SHORT, 6>{1, 2, 3, 4, 5, 6}));
}

TEST(FDKDeinterleaveLongToLongTest,
     WritesInterleavedLongSamplesAsPlanarLongSamples) {
  const std::array<LONG, 6> input = {11, 21, 12, 22, 13, 23};
  std::array<LONG, 6> output = {};

  FDK_deinterleave(input.data(), output.data(), 2, 3, 3);

  EXPECT_EQ(output, (std::array<LONG, 6>{11, 12, 13, 21, 22, 23}));
}

TEST(FDKDeinterleaveShortToShortTest,
     WritesInterleavedShortSamplesAsPlanarShortSamples) {
  const std::array<SHORT, 6> input = {11, 21, 12, 22, 13, 23};
  std::array<SHORT, 6> output = {};

  FDK_deinterleave(input.data(), output.data(), 2, 3, 3);

  EXPECT_EQ(output, (std::array<SHORT, 6>{11, 12, 13, 21, 22, 23}));
}

TEST(FDKDeinterleaveShortToLongTest,
     ConvertsInterleavedShortSamplesToPlanarLongSamples) {
  const std::array<SHORT, 6> input = {1, 4, 2, 5, 3, 6};
  std::array<LONG, 6> output = {};

  FDK_deinterleave(input.data(), output.data(), 2, 3, 3);

  EXPECT_EQ(output, (std::array<LONG, 6>{(LONG)1 << 16, (LONG)2 << 16,
                                         (LONG)3 << 16, (LONG)4 << 16,
                                         (LONG)5 << 16, (LONG)6 << 16}));
}
