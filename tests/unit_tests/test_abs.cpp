#include <gtest/gtest.h>

#include "common_fix.h"
#include "abs.h"

TEST(FixabsDTest, ReturnsMagnitudeForNegativeValue) {
  EXPECT_EQ(fixabs_D(static_cast<FIXP_DBL>(-123456)),
            static_cast<FIXP_DBL>(123456));
}

TEST(FixabsITest, ReturnsPositiveValueUnchanged) {
  EXPECT_EQ(fixabs_I(static_cast<INT>(73)), static_cast<INT>(73));
}

TEST(FixabsITest, ReturnsMagnitudeForNegativeValue) {
  EXPECT_EQ(fixabs_I(static_cast<INT>(-73)), static_cast<INT>(73));
}

TEST(FixabsSTest, ReturnsPositiveValueUnchanged) {
  EXPECT_EQ(fixabs_S(static_cast<FIXP_SGL>(1234)),
            static_cast<FIXP_SGL>(1234));
}

TEST(FixabsSTest, ReturnsMagnitudeForNegativeValue) {
  EXPECT_EQ(fixabs_S(static_cast<FIXP_SGL>(-1234)),
            static_cast<FIXP_SGL>(1234));
}
