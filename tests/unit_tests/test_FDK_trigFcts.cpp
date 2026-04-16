#include <gtest/gtest.h>

#include "FDK_trigFcts.h"

extern void fixp_cos_sin(FIXP_DBL x, int scale, FIXP_DBL *cos,
                         FIXP_DBL *sin);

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

TEST(FixpAtanTest, ReturnsSignedResultForSmallInputs) {
  const FIXP_DBL positive = fixp_atan(FL2FXCONST_DBL(0.005));
  const FIXP_DBL negative = fixp_atan(FL2FXCONST_DBL(-0.005));

  EXPECT_GT(positive, 0);
  EXPECT_LT(negative, 0);
}

TEST(FixpAtanTest, ReturnsPositiveResultForTransitionRangeInput) {
  EXPECT_GT(fixp_atan(FL2FXCONST_DBL(0.018)), 0);
}

TEST(FixpAtanTest, ReturnsPositiveResultForLargeInput) {
  EXPECT_GT(fixp_atan(FL2FXCONST_DBL(0.5)), 0);
}

TEST(FixpAtan2Test, ReturnsSignedAnglesForCartesianQuadrants) {
  EXPECT_GT(fixp_atan2(FL2FXCONST_DBL(0.25), FL2FXCONST_DBL(0.5)), 0);
  EXPECT_GT(fixp_atan2(FL2FXCONST_DBL(0.25), FL2FXCONST_DBL(-0.5)), 0);
  EXPECT_LT(fixp_atan2(FL2FXCONST_DBL(-0.25), FL2FXCONST_DBL(0.5)), 0);
  EXPECT_LT(fixp_atan2(FL2FXCONST_DBL(-0.25), FL2FXCONST_DBL(-0.5)), 0);
}

TEST(FixpAtan2Test, ReturnsAxisAnglesWhenEitherCoordinateIsZero) {
  EXPECT_GT(fixp_atan2(FL2FXCONST_DBL(0.25), 0), 0);
  EXPECT_LT(fixp_atan2(FL2FXCONST_DBL(-0.25), 0), 0);
  EXPECT_EQ(fixp_atan2(0, FL2FXCONST_DBL(0.25)), 0);
  EXPECT_GT(fixp_atan2(0, FL2FXCONST_DBL(-0.25)), 0);
  EXPECT_EQ(fixp_atan2(0, 0), 0);
}

TEST(FixpAtan2Test, HandlesLargeMagnitudeRatiosNearVerticalAxis) {
  EXPECT_GT(fixp_atan2(FL2FXCONST_DBL(0.5), 1), 0);
  EXPECT_LT(fixp_atan2(FL2FXCONST_DBL(-0.5), 1), 0);
}

TEST(FixpSinCosTest, ReturnsExpectedSignsForPublicWrappers) {
  EXPECT_EQ(fixp_sin(0, 2), 0);
  EXPECT_GT(fixp_cos(0, 2), 0);
  EXPECT_GT(fixp_sin(FL2FXCONST_DBL(0.5), 2), 0);
  EXPECT_LT(fixp_cos(FL2FXCONST_DBL(0.5), 2), 0);
}

TEST(FixpCosSinTest, WritesCosineAndSineForSingleAngle) {
  FIXP_DBL cosine = 0;
  FIXP_DBL sine = 0;

  fixp_cos_sin(FL2FXCONST_DBL(0.9), 2, &cosine, &sine);

  EXPECT_LT(cosine, 0);
  EXPECT_LT(sine, 0);
}
