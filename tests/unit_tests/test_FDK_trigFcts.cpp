#include <gtest/gtest.h>

#include "FDK_trigFcts.h"

namespace {

struct SinCosPair {
  FIXP_DBL sine;
  FIXP_DBL cosine;
};

SinCosPair LookupSinCos(FIXP_DBL angle, int scale) {
  SinCosPair result = {};
  fixp_sin_cos_residual_inline(angle, scale, &result.sine, &result.cosine);
  return result;
}

}  // namespace

TEST(FixpSinCosResidualInlineTest, ReturnsZeroSineAndPositiveCosineAtZero) {
  const SinCosPair result = LookupSinCos(0, 2);

  EXPECT_EQ(result.sine, 0);
  EXPECT_GT(result.cosine, 0);
}

TEST(FixpSinCosResidualInlineTest, ReturnsPositiveSineAndCosineInFirstQuadrant) {
  const SinCosPair result = LookupSinCos(FL2FXCONST_DBL(0.25), 2);

  EXPECT_GT(result.sine, 0);
  EXPECT_GT(result.cosine, 0);
}

TEST(FixpSinCosResidualInlineTest, ReturnsPositiveSineAndNegativeCosineInSecondQuadrant) {
  const SinCosPair result = LookupSinCos(FL2FXCONST_DBL(0.5), 2);

  EXPECT_GT(result.sine, 0);
  EXPECT_LT(result.cosine, 0);
}

TEST(FixpSinCosResidualInlineTest, ReturnsNegativeSineAndCosineInThirdQuadrant) {
  const SinCosPair result = LookupSinCos(FL2FXCONST_DBL(0.9), 2);

  EXPECT_LT(result.sine, 0);
  EXPECT_LT(result.cosine, 0);
}

TEST(InlineFixpCosSinTest, WritesCosineAndSineForBothAngles) {
  FIXP_DBL output[4] = {};

  inline_fixp_cos_sin(0, FL2FXCONST_DBL(0.5), 2, output);

  EXPECT_GT(output[0], 0);
  EXPECT_EQ(output[1], 0);
  EXPECT_LT(output[2], 0);
  EXPECT_GT(output[3], 0);
}
