#include <gtest/gtest.h>

#include "interface.h"

TEST(IsLowDelayTest, ReturnsTrueForErAacLd) {
  EXPECT_TRUE(isLowDelay(AOT_ER_AAC_LD));
}

TEST(IsLowDelayTest, ReturnsTrueForErAacEld) {
  EXPECT_TRUE(isLowDelay(AOT_ER_AAC_ELD));
}

TEST(IsLowDelayTest, ReturnsFalseForAacLc) {
  EXPECT_FALSE(isLowDelay(AOT_AAC_LC));
}
