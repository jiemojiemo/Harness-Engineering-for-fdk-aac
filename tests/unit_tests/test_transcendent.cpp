#include <cmath>

#include <gtest/gtest.h>

#include "transcendent.h"

namespace {

double ToDouble(FIXP_SGL value) {
  return static_cast<double>(value) / static_cast<double>(1 << (FRACT_BITS - 1));
}

double ToDouble(FIXP_DBL value) {
  return static_cast<double>(value) /
         static_cast<double>(1ULL << (DFRACT_BITS - 1));
}

template <typename T>
double MantExpValue(T mantissa, int exponent) {
  return std::ldexp(ToDouble(mantissa), exponent);
}

}  // namespace

TEST(FdkGetNumOctavesDiv8Test, ReturnsOneEighthForOneOctaveStep) {
  EXPECT_EQ(FDK_getNumOctavesDiv8(64, 128), FL2FXCONST_SGL(0.125f));
}

TEST(FdkAddMantExpSglTest, KeepsLargerExponentWhenAlignedSumFits) {
  FIXP_SGL sum = 0;
  SCHAR exponent = 0;

  FDK_add_MantExp(FL2FXCONST_SGL(0.25f), 2, FL2FXCONST_SGL(0.25f), 0, &sum,
                  &exponent);

  EXPECT_EQ(exponent, 2);
  EXPECT_NEAR(MantExpValue(sum, exponent), 1.25, 1e-3);
}

TEST(FdkAddMantExpSglTest, RenormalizesPositiveOverflow) {
  FIXP_SGL sum = 0;
  SCHAR exponent = 0;

  FDK_add_MantExp(FL2FXCONST_SGL(0.75f), 0, FL2FXCONST_SGL(0.75f), 0, &sum,
                  &exponent);

  EXPECT_EQ(exponent, 1);
  EXPECT_NEAR(MantExpValue(sum, exponent), 1.5, 1e-3);
}

TEST(FdkAddMantExpSglTest, RenormalizesNegativeOverflow) {
  FIXP_SGL sum = 0;
  SCHAR exponent = 0;

  FDK_add_MantExp(FL2FXCONST_SGL(-0.75f), 0, FL2FXCONST_SGL(-0.75f), 0, &sum,
                  &exponent);

  EXPECT_EQ(exponent, 1);
  EXPECT_NEAR(MantExpValue(sum, exponent), -1.5, 1e-3);
}

TEST(FdkAddMantExpSglTest, ClampsShiftDistanceForLargeExponentGap) {
  FIXP_SGL sum = 0;
  SCHAR exponent = 0;

  FDK_add_MantExp(FL2FXCONST_SGL(0.25f), 40, FL2FXCONST_SGL(0.25f), 0, &sum,
                  &exponent);

  EXPECT_EQ(sum, FL2FXCONST_SGL(0.25f));
  EXPECT_EQ(exponent, 40);
}

TEST(FdkAddMantExpDblTest, KeepsSecondExponentWhenFirstIsSmaller) {
  FIXP_DBL sum = 0;
  SCHAR exponent = 0;

  FDK_add_MantExp(FL2FXCONST_DBL(0.25f), 0, FL2FXCONST_DBL(0.25f), 2, &sum,
                  &exponent);

  EXPECT_EQ(exponent, 2);
  EXPECT_NEAR(MantExpValue(sum, exponent), 1.25, 1e-6);
}

TEST(FdkAddMantExpDblTest, RenormalizesPositiveOverflow) {
  FIXP_DBL sum = 0;
  SCHAR exponent = 0;

  FDK_add_MantExp(FL2FXCONST_DBL(0.75f), 0, FL2FXCONST_DBL(0.75f), 0, &sum,
                  &exponent);

  EXPECT_EQ(exponent, 1);
  EXPECT_NEAR(MantExpValue(sum, exponent), 1.5, 1e-6);
}

TEST(FdkAddMantExpDblTest, RenormalizesNegativeOverflow) {
  FIXP_DBL sum = 0;
  SCHAR exponent = 0;

  FDK_add_MantExp(FL2FXCONST_DBL(-0.75f), 0, FL2FXCONST_DBL(-0.75f), 0, &sum,
                  &exponent);

  EXPECT_EQ(exponent, 1);
  EXPECT_NEAR(MantExpValue(sum, exponent), -1.5, 1e-6);
}

TEST(FdkAddMantExpDblTest, ClampsShiftDistanceForLargeExponentGap) {
  FIXP_DBL sum = 0;
  SCHAR exponent = 0;

  FDK_add_MantExp(FL2FXCONST_DBL(0.25f), 40, FL2FXCONST_DBL(0.25f), 0, &sum,
                  &exponent);

  EXPECT_EQ(sum, FL2FXCONST_DBL(0.25f));
  EXPECT_EQ(exponent, 40);
}

TEST(FdkDivideMantExpSglTest, UsesLookupTableForNormalizedDivisor) {
  FIXP_SGL quotient = 0;
  SCHAR exponent = 0;

  FDK_divide_MantExp(FL2FXCONST_SGL(0.25f), 1, FL2FXCONST_SGL(0.75f), 0,
                     &quotient, &exponent);

  EXPECT_NEAR(MantExpValue(quotient, exponent), 2.0 / 3.0, 2e-2);
}

TEST(FdkDivideMantExpSglTest, FallsBackForTinyDivisorIndex) {
  FIXP_SGL quotient = 0;
  SCHAR exponent = 0;

  FDK_divide_MantExp(FL2FXCONST_SGL(0.25f), 0, static_cast<FIXP_SGL>(1), 0,
                     &quotient, &exponent);

  EXPECT_GT(quotient, 0);
  EXPECT_GE(ToDouble(quotient), 0.5);
  EXPECT_LT(ToDouble(quotient), 1.0);
  EXPECT_GT(MantExpValue(quotient, exponent), 1.0);
}

TEST(FdkDivideMantExpDblTest, UsesLookupTableForNormalizedDivisor) {
  FIXP_DBL quotient = 0;
  SCHAR exponent = 0;

  FDK_divide_MantExp(FL2FXCONST_DBL(0.25f), 1, FL2FXCONST_DBL(0.75f), 0,
                     &quotient, &exponent);

  EXPECT_NEAR(MantExpValue(quotient, exponent), 2.0 / 3.0, 2e-2);
}

TEST(FdkDivideMantExpDblTest, FallsBackForTinyDivisorIndex) {
  FIXP_DBL quotient = 0;
  SCHAR exponent = 0;

  FDK_divide_MantExp(FL2FXCONST_DBL(0.25f), 0, static_cast<FIXP_DBL>(1), 0,
                     &quotient, &exponent);

  EXPECT_GT(quotient, 0);
  EXPECT_GE(ToDouble(quotient), 0.5);
  EXPECT_LT(ToDouble(quotient), 1.0);
  EXPECT_GT(MantExpValue(quotient, exponent), 1.0);
}

TEST(FdkSqrtMantExpTest, WritesLookupResultWhenDestinationMatchesExponent) {
  FIXP_DBL mantissa = FL2FXCONST_DBL(0.25f);
  SCHAR exponent = 0;
  int expectedExponent = exponent;
  const FIXP_DBL expectedMantissa = sqrtFixp_lookup(mantissa, &expectedExponent);

  FDK_sqrt_MantExp(&mantissa, &exponent, &exponent);

  EXPECT_EQ(mantissa, expectedMantissa);
  EXPECT_EQ(exponent, expectedExponent);
}

TEST(FdkSqrtMantExpTest, LeftShiftsWhenDestinationScaleIsSmaller) {
  FIXP_DBL mantissa = FL2FXCONST_DBL(0.25f);
  SCHAR exponent = 0;
  int expectedExponent = exponent;
  const FIXP_DBL expectedMantissa = sqrtFixp_lookup(mantissa, &expectedExponent);
  const SCHAR destinationScale = static_cast<SCHAR>(expectedExponent - 1);

  FDK_sqrt_MantExp(&mantissa, &exponent, &destinationScale);

  EXPECT_EQ(mantissa, expectedMantissa << 1);
  EXPECT_EQ(exponent, destinationScale);
}

TEST(FdkSqrtMantExpTest, RightShiftsWhenDestinationScaleIsLarger) {
  FIXP_DBL mantissa = FL2FXCONST_DBL(0.25f);
  SCHAR exponent = 0;
  int expectedExponent = exponent;
  const FIXP_DBL expectedMantissa = sqrtFixp_lookup(mantissa, &expectedExponent);
  const SCHAR destinationScale = static_cast<SCHAR>(expectedExponent + 1);

  FDK_sqrt_MantExp(&mantissa, &exponent, &destinationScale);

  EXPECT_EQ(mantissa, expectedMantissa >> 1);
  EXPECT_EQ(exponent, destinationScale);
}
