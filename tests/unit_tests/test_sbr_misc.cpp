#include <array>

#include <gtest/gtest.h>

#include "sbr_misc.h"

TEST(FDKsbrEncShellsortFractTest, SortsFractionalValuesAscending) {
  std::array<FIXP_DBL, 7> values = {5, -2, 5, 0, 9, -7, 3};

  FDKsbrEnc_Shellsort_fract(values.data(), values.size());

  EXPECT_EQ(values, (std::array<FIXP_DBL, 7>{-7, -2, 0, 3, 5, 5, 9}));
}

TEST(FDKsbrEncShellsortIntTest, SortsIntegerValuesAscending) {
  std::array<INT, 7> values = {4, -1, 8, 4, 0, 3, -5};

  FDKsbrEnc_Shellsort_int(values.data(), values.size());

  EXPECT_EQ(values, (std::array<INT, 7>{-5, -1, 0, 3, 4, 4, 8}));
}

TEST(FDKsbrEncAddLeftTest, PrependsValueAndIncrementsLength) {
  std::array<INT, 4> values = {10, 20, 0, 0};
  INT length = 2;

  FDKsbrEnc_AddLeft(values.data(), &length, 5);

  EXPECT_EQ(length, 3);
  EXPECT_EQ(values, (std::array<INT, 4>{5, 10, 20, 0}));
}

TEST(FDKsbrEncAddRightTest, AppendsValueAndIncrementsLength) {
  std::array<INT, 4> values = {10, 20, 0, 0};
  INT length = 2;

  FDKsbrEnc_AddRight(values.data(), &length, 30);

  EXPECT_EQ(length, 3);
  EXPECT_EQ(values, (std::array<INT, 4>{10, 20, 30, 0}));
}

TEST(FDKsbrEncAddVecLeftTest, PrependsSourceValuesInOriginalOrder) {
  std::array<INT, 6> values = {10, 20, 0, 0, 0, 0};
  std::array<INT, 3> source = {1, 2, 3};
  INT length = 2;

  FDKsbrEnc_AddVecLeft(values.data(), &length, source.data(), source.size());

  EXPECT_EQ(length, 5);
  EXPECT_EQ(values, (std::array<INT, 6>{1, 2, 3, 10, 20, 0}));
}

TEST(FDKsbrEncAddVecRightTest, AppendsSourceValuesInOriginalOrder) {
  std::array<INT, 6> values = {10, 20, 0, 0, 0, 0};
  std::array<INT, 3> source = {1, 2, 3};
  INT length = 2;

  FDKsbrEnc_AddVecRight(values.data(), &length, source.data(), source.size());

  EXPECT_EQ(length, 5);
  EXPECT_EQ(values, (std::array<INT, 6>{10, 20, 1, 2, 3, 0}));
}

TEST(FDKsbrEncLsiDivideScaleFractTest, ReturnsZeroForZeroNumerator) {
  FIXP_DBL result = FDKsbrEnc_LSI_divide_scale_fract(
      0, FL2FXCONST_DBL(0.5f), FL2FXCONST_DBL(0.5f));

  EXPECT_EQ(result, 0);
}

TEST(FDKsbrEncLsiDivideScaleFractTest, ReturnsScaledFractionWhenRatioFits) {
  FIXP_DBL result = FDKsbrEnc_LSI_divide_scale_fract(
      FL2FXCONST_DBL(0.25f), FL2FXCONST_DBL(0.5f),
      FL2FXCONST_DBL(0.5f));

  EXPECT_GT(result, 0);
  EXPECT_LT(result, (FIXP_DBL)MAXVAL_DBL);
}

TEST(FDKsbrEncLsiDivideScaleFractTest, SaturatesWhenRatioDoesNotFit) {
  FIXP_DBL result = FDKsbrEnc_LSI_divide_scale_fract(
      2, 1, FL2FXCONST_DBL(0.5f));

  EXPECT_EQ(result, (FIXP_DBL)MAXVAL_DBL);
}
