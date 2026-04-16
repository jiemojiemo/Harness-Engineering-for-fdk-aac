#include <gtest/gtest.h>

#include "usacdec_lpd.h"

TEST(CLpdFacGetLengthTest, ReturnsLongLengthForNonShortBlock) {
  EXPECT_EQ(CLpd_FAC_getLength(1, 128), 128);
}

TEST(CLpdFacGetLengthTest, ReturnsHalfLengthForShortBlock) {
  EXPECT_EQ(CLpd_FAC_getLength(0, 128), 64);
}

TEST(UsacRandomSignTest, UpdatesSeedAndReturnsMaskedSignBit) {
  ULONG seed = 1;

  const int sign = UsacRandomSign(&seed);

  EXPECT_EQ(seed, 69074UL);
  EXPECT_EQ(sign, 0x10000);
}
