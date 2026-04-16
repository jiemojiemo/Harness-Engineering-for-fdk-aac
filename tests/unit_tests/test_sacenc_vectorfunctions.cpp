#include <gtest/gtest.h>

#include <array>

#include "sacenc_vectorfunctions.h"

TEST(FDKmemcpyFlexTest, CopiesSamplesUsingSourceAndDestinationStrides) {
  const std::array<INT, 6> source = {10, 11, 20, 21, 30, 31};
  std::array<INT, 7> destination = {0, -1, 0, -1, 0, -1, 0};

  FDKmemcpy_flex(destination.data(), 2, source.data(), 2, 3);

  EXPECT_EQ(destination[0], 10);
  EXPECT_EQ(destination[1], -1);
  EXPECT_EQ(destination[2], 20);
  EXPECT_EQ(destination[3], -1);
  EXPECT_EQ(destination[4], 30);
  EXPECT_EQ(destination[5], -1);
  EXPECT_EQ(destination[6], 0);
}

TEST(FDKmemsetFlexTest, SetsOnlyRequestedSamples) {
  std::array<INT, 4> values = {1, 2, 3, 4};

  FDKmemset_flex(values.data(), 7, 3);

  EXPECT_EQ(values[0], 7);
  EXPECT_EQ(values[1], 7);
  EXPECT_EQ(values[2], 7);
  EXPECT_EQ(values[3], 4);
}
