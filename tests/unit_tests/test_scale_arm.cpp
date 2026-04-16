#include <gtest/gtest.h>

#include "common_fix.h"
#include "arm/scale_arm.h"

TEST(ScaleValueInPlaceTest, ShiftsLeftForNonNegativeScale) {
  FIXP_DBL value = 3;

  scaleValueInPlace(&value, 2);

  EXPECT_EQ(value, 12);
}

TEST(ScaleValueInPlaceTest, ShiftsRightForNegativeScale) {
  FIXP_DBL value = 16;

  scaleValueInPlace(&value, -2);

  EXPECT_EQ(value, 4);
}

TEST(SaturateRightShiftTest, ReturnsShiftedValueWhenInRange) {
  EXPECT_EQ(SATURATE_RIGHT_SHIFT(100, 1, 16), 50);
}

TEST(SaturateRightShiftTest, SaturatesPositiveValuesAboveRange) {
  EXPECT_EQ(SATURATE_RIGHT_SHIFT(0x7fffffff, 0, 16), 32767);
}

TEST(SaturateLeftShiftTest, ReturnsShiftedValueWhenInRange) {
  EXPECT_EQ(SATURATE_LEFT_SHIFT(100, 1, 16), 200);
}

TEST(SaturateLeftShiftTest, SaturatesPositiveValuesAboveRange) {
  EXPECT_EQ(SATURATE_LEFT_SHIFT(20000, 1, 16), 32767);
}
