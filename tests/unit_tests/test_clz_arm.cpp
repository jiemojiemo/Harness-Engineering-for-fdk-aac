#include <gtest/gtest.h>

#include "common_fix.h"

TEST(FixnormzDTest, CountsLeadingZerosForSingleLowBit) {
  EXPECT_EQ(fixnormz_D(1), 31);
}

TEST(FixnormDTest, ReturnsZeroForZeroInput) {
  EXPECT_EQ(fixnorm_D(0), 0);
}

TEST(FixnormDTest, CountsLeadingBitsForNegativeInput) {
  EXPECT_EQ(fixnorm_D(static_cast<LONG>(-1)), 31);
}

TEST(FixnormzSTest, ReturnsSixteenForZeroShortInput) {
  EXPECT_EQ(fixnormz_S(0), 16);
}

TEST(FixnormzSTest, CountsLeadingZerosForNonZeroShortInput) {
  EXPECT_EQ(fixnormz_S(0x4000), 1);
}

TEST(FixnormSTest, ReturnsZeroForZeroShortInput) {
  EXPECT_EQ(fixnorm_S(static_cast<SHORT>(0)), 0);
}

TEST(FixnormSTest, CountsLeadingBitsForNegativeShortInput) {
  EXPECT_EQ(fixnorm_S(static_cast<SHORT>(-1)), 15);
}
