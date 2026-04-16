#include <gtest/gtest.h>

#include "common_fix.h"
#include "scale.h"

TEST(ScaleValueTest, ScalesSinglePrecisionValueLeftForPositiveScale) {
  FIXP_SGL value = 3;

  FIXP_SGL scaled = scaleValue(value, 2);

  EXPECT_EQ(scaled, 12);
}

TEST(ScaleValueTest, ScalesSinglePrecisionValueRightForNegativeScale) {
  FIXP_SGL value = 16;

  FIXP_SGL scaled = scaleValue(value, -2);

  EXPECT_EQ(scaled, 4);
}

TEST(ScaleValueSaturateTest, SaturatesPositiveLeftShiftOverflow) {
  FIXP_DBL value = (FIXP_DBL)0x40000000;

  FIXP_DBL scaled = scaleValueSaturate(value, 1);

  EXPECT_EQ(scaled, (FIXP_DBL)MAXVAL_DBL);
}

TEST(ScaleValueSaturateTest, SaturatesNegativeLeftShiftOverflow) {
  FIXP_DBL value = (FIXP_DBL)-0x40000000;

  FIXP_DBL scaled = scaleValueSaturate(value, 2);

  EXPECT_EQ(scaled, (FIXP_DBL)MINVAL_DBL + (FIXP_DBL)1);
}

TEST(ScaleValueSaturateTest, ScalesLeftWhenHeadroomAllowsIt) {
  FIXP_DBL value = 5;

  FIXP_DBL scaled = scaleValueSaturate(value, 2);

  EXPECT_EQ(scaled, 20);
}

TEST(ScaleValueSaturateTest, ClearsRightShiftWhenMagnitudeIsTooSmall) {
  FIXP_DBL value = 1;

  FIXP_DBL scaled = scaleValueSaturate(value, -1);

  EXPECT_EQ(scaled, 0);
}

TEST(ScaleValueSaturateTest, ScalesRightWhenMagnitudeRemainsRepresentable) {
  FIXP_DBL value = 64;

  FIXP_DBL scaled = scaleValueSaturate(value, -1);

  EXPECT_EQ(scaled, 32);
}

TEST(SaturateShiftTest, UsesLeftShiftForNegativeScale) {
  LONG value = 100;
  INT scale = -1;

  EXPECT_EQ(SATURATE_SHIFT(value, scale, 16), 200);
}

TEST(SaturateShiftTest, UsesRightShiftForPositiveScale) {
  LONG value = 100;
  INT scale = 1;

  EXPECT_EQ(SATURATE_SHIFT(value, scale, 16), 50);
}

TEST(SaturateLeftShiftAltTest, ReturnsShiftedValueWhenInRange) {
  LONG value = 100;

  EXPECT_EQ(SATURATE_LEFT_SHIFT_ALT(value, 1, 16), 200);
}

TEST(SaturateLeftShiftAltTest, SaturatesPositiveValuesAboveRange) {
  LONG value = 20000;

  EXPECT_EQ(SATURATE_LEFT_SHIFT_ALT(value, 1, 16), 32767);
}

TEST(SaturateLeftShiftAltTest, SaturatesNegativeValuesAboveRange) {
  LONG value = -20000;

  EXPECT_EQ(SATURATE_LEFT_SHIFT_ALT(value, 1, 16), -32767);
}
