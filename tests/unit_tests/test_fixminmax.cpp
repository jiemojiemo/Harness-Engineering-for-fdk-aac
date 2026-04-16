#include <gtest/gtest.h>

#include "common_fix.h"
#include "fixminmax.h"

TEST(FixminTest, ReturnsFirstValueWhenItIsSmaller) {
  EXPECT_EQ(fixmin(static_cast<INT>(3), static_cast<INT>(8)),
            static_cast<INT>(3));
}

TEST(FixminTest, ReturnsSecondValueWhenItIsSmaller) {
  EXPECT_EQ(fixmin(static_cast<INT>(8), static_cast<INT>(3)),
            static_cast<INT>(3));
}

TEST(FixmaxTest, ReturnsFirstValueWhenItIsLarger) {
  EXPECT_EQ(fixmax(static_cast<INT>(8), static_cast<INT>(3)),
            static_cast<INT>(8));
}

TEST(FixmaxTest, ReturnsSecondValueWhenItIsLarger) {
  EXPECT_EQ(fixmax(static_cast<INT>(3), static_cast<INT>(8)),
            static_cast<INT>(8));
}

TEST(FixminmaxMacroTest, PreservesSignedDoublePrecisionType) {
  EXPECT_EQ(fixmin_D(static_cast<FIXP_DBL>(-9), static_cast<FIXP_DBL>(4)),
            static_cast<FIXP_DBL>(-9));
  EXPECT_EQ(fixmax_D(static_cast<FIXP_DBL>(-9), static_cast<FIXP_DBL>(4)),
            static_cast<FIXP_DBL>(4));
}

TEST(FixminmaxMacroTest, PreservesSignedSinglePrecisionType) {
  EXPECT_EQ(fixmin_S(static_cast<FIXP_SGL>(-5), static_cast<FIXP_SGL>(2)),
            static_cast<FIXP_SGL>(-5));
  EXPECT_EQ(fixmax_S(static_cast<FIXP_SGL>(-5), static_cast<FIXP_SGL>(2)),
            static_cast<FIXP_SGL>(2));
}

TEST(FixminmaxMacroTest, PreservesSignedIntegerType) {
  EXPECT_EQ(fixmin_I(static_cast<INT>(-12), static_cast<INT>(7)),
            static_cast<INT>(-12));
  EXPECT_EQ(fixmax_I(static_cast<INT>(-12), static_cast<INT>(7)),
            static_cast<INT>(7));
}

TEST(FixminmaxMacroTest, PreservesUnsignedIntegerType) {
  EXPECT_EQ(fixmin_UI(static_cast<UINT>(12), static_cast<UINT>(7)),
            static_cast<UINT>(7));
  EXPECT_EQ(fixmax_UI(static_cast<UINT>(12), static_cast<UINT>(7)),
            static_cast<UINT>(12));
}
