#include <gtest/gtest.h>

#include <array>

#include "sacenc_vectorfunctions.h"

namespace {

FIXP_DPK MakeDpk(FIXP_DBL re, FIXP_DBL im) {
  FIXP_DPK value = {};
  value.v.re = re;
  value.v.im = im;
  return value;
}

FIXP_DBL ReferenceSumUpCplxPow2(const FIXP_DPK* x, int scaleMode,
                                int inScaleFactor, int* outScaleFactor,
                                int n) {
  int cs;

  if (scaleMode == SUM_UP_DYNAMIC_SCALE) {
    FIXP_DBL maxVal = FL2FXCONST_DBL(0.0f);
    for (int i = 0; i < n; ++i) {
      maxVal |= fAbs(x[i].v.re);
      maxVal |= fAbs(x[i].v.im);
    }
    cs = inScaleFactor - fixMax(0, CntLeadingZeros(maxVal) - 1);
  } else {
    cs = inScaleFactor;
  }

  *outScaleFactor = 2 * cs + 2;
  cs = fixMax(fixMin(cs, DFRACT_BITS - 1), -(DFRACT_BITS - 1));

  FIXP_DBL re = FL2FXCONST_DBL(0.0);
  FIXP_DBL im = FL2FXCONST_DBL(0.0);

  if (cs < 0) {
    cs = -cs;
    for (int i = 0; i < n; ++i) {
      re += fPow2Div2(x[i].v.re << cs);
      im += fPow2Div2(x[i].v.im << cs);
    }
  } else {
    cs = 2 * cs;
    for (int i = 0; i < n; ++i) {
      re += fPow2Div2(x[i].v.re) >> cs;
      im += fPow2Div2(x[i].v.im) >> cs;
    }
  }

  return (re >> 1) + (im >> 1);
}

FIXP_DPK ReferenceScalarProduct(const FIXP_DPK* const* x,
                                const FIXP_DPK* const* y, int scaleX,
                                int scaleY, int* scaleZ, int sDim1, int nDim1,
                                int sDim2, int nDim2) {
  int sx = fixMax(fixMin(scaleX, DFRACT_BITS - 1), -(DFRACT_BITS - 1));
  int sy = fixMax(fixMin(scaleY, DFRACT_BITS - 1), -(DFRACT_BITS - 1));

  *scaleZ = sx + sy + 2;

  FIXP_DBL re = 0;
  FIXP_DBL im = 0;

  if ((sx < 0) && (sy < 0)) {
    sx = -sx;
    sy = -sy;
    for (int i = sDim1; i < nDim1; ++i) {
      for (int j = sDim2; j < nDim2; ++j) {
        const FIXP_DBL xre = x[i][j].v.re << sx;
        const FIXP_DBL xim = x[i][j].v.im << sx;
        const FIXP_DBL yre = y[i][j].v.re << sy;
        const FIXP_DBL yim = y[i][j].v.im << sy;
        re += fMultDiv2(xre, yre) + fMultDiv2(xim, yim);
        im += fMultDiv2(xim, yre) - fMultDiv2(xre, yim);
      }
    }
  } else if ((sx >= 0) && (sy >= 0)) {
    for (int i = sDim1; i < nDim1; ++i) {
      for (int j = sDim2; j < nDim2; ++j) {
        const FIXP_DBL xre = x[i][j].v.re;
        const FIXP_DBL xim = x[i][j].v.im;
        const FIXP_DBL yre = y[i][j].v.re;
        const FIXP_DBL yim = y[i][j].v.im;
        re += (fMultDiv2(xre, yre) + fMultDiv2(xim, yim)) >> (sx + sy);
        im += (fMultDiv2(xim, yre) - fMultDiv2(xre, yim)) >> (sx + sy);
      }
    }
  } else if ((sx < 0) && (sy >= 0)) {
    sx = -sx;
    for (int i = sDim1; i < nDim1; ++i) {
      for (int j = sDim2; j < nDim2; ++j) {
        const FIXP_DBL xre = x[i][j].v.re << sx;
        const FIXP_DBL xim = x[i][j].v.im << sx;
        const FIXP_DBL yre = y[i][j].v.re;
        const FIXP_DBL yim = y[i][j].v.im;
        re += (fMultDiv2(xre, yre) + fMultDiv2(xim, yim)) >> sy;
        im += (fMultDiv2(xim, yre) - fMultDiv2(xre, yim)) >> sy;
      }
    }
  } else {
    sy = -sy;
    for (int i = sDim1; i < nDim1; ++i) {
      for (int j = sDim2; j < nDim2; ++j) {
        const FIXP_DBL xre = x[i][j].v.re;
        const FIXP_DBL xim = x[i][j].v.im;
        const FIXP_DBL yre = y[i][j].v.re << sy;
        const FIXP_DBL yim = y[i][j].v.im << sy;
        re += (fMultDiv2(xre, yre) + fMultDiv2(xim, yim)) >> sx;
        im += (fMultDiv2(xim, yre) - fMultDiv2(xre, yim)) >> sx;
      }
    }
  }

  FIXP_DPK result = {};
  result.v.re = re >> 1;
  result.v.im = im >> 1;
  return result;
}

}  // namespace

TEST(FDKmemcpyFlexTest, CopiesSamplesUsingSourceAndDestinationStrides) {
  const std::array<INT, 6> source = {10, 11, 20, 21, 30, 31};
  std::array<INT, 7> destination = {0, -1, 0, -1, 0, -1, 0};

  FDKmemcpy_flex(destination.data(), 2, source.data(), 2, 3);

  EXPECT_EQ(destination[0], 10);
  EXPECT_EQ(destination[1], -1);
  EXPECT_EQ(destination[2], 20);
  EXPECT_EQ(destination[3], -1);
  EXPECT_EQ(destination[4], 30);
  EXPECT_EQ(destination[5], -1);
  EXPECT_EQ(destination[6], 0);
}

TEST(FDKmemsetFlexTest, SetsOnlyRequestedSamples) {
  std::array<INT, 4> values = {1, 2, 3, 4};

  FDKmemset_flex(values.data(), 7, 3);

  EXPECT_EQ(values[0], 7);
  EXPECT_EQ(values[1], 7);
  EXPECT_EQ(values[2], 7);
  EXPECT_EQ(values[3], 4);
}

TEST(SacencVectorFunctionsTest, SumUpCplxPow2SupportsStaticAndDynamicScaling) {
  const std::array<FIXP_DPK, 2> values = {
      MakeDpk(FL2FXCONST_DBL(0.125f), FL2FXCONST_DBL(0.0625f)),
      MakeDpk(FL2FXCONST_DBL(0.25f), FL2FXCONST_DBL(0.125f)),
  };
  int expectedStaticScale = 0;
  int expectedDynamicScale = 0;
  int actualStaticScale = 0;
  int actualDynamicScale = 0;

  const auto expectedStatic = ReferenceSumUpCplxPow2(
      values.data(), SUM_UP_STATIC_SCALE, -1, &expectedStaticScale,
      static_cast<int>(values.size()));
  const auto actualStatic =
      sumUpCplxPow2(values.data(), SUM_UP_STATIC_SCALE, -1, &actualStaticScale,
                    static_cast<int>(values.size()));
  const auto expectedDynamic = ReferenceSumUpCplxPow2(
      values.data(), SUM_UP_DYNAMIC_SCALE, 1, &expectedDynamicScale,
      static_cast<int>(values.size()));
  const auto actualDynamic =
      sumUpCplxPow2(values.data(), SUM_UP_DYNAMIC_SCALE, 1, &actualDynamicScale,
                    static_cast<int>(values.size()));

  EXPECT_EQ(actualStaticScale, expectedStaticScale);
  EXPECT_EQ(actualStatic, expectedStatic);
  EXPECT_EQ(actualDynamicScale, expectedDynamicScale);
  EXPECT_EQ(actualDynamic, expectedDynamic);
}

TEST(SacencVectorFunctionsTest, SumUpCplxPow2Dim2AccumulatesSelectedSubmatrix) {
  const std::array<std::array<FIXP_DPK, 3>, 2> matrix = {{
      {MakeDpk(FL2FXCONST_DBL(0.125f), FL2FXCONST_DBL(0.0625f)),
       MakeDpk(FL2FXCONST_DBL(0.25f), FL2FXCONST_DBL(0.125f)),
       MakeDpk(FL2FXCONST_DBL(0.0f), FL2FXCONST_DBL(0.0f))},
      {MakeDpk(FL2FXCONST_DBL(0.0625f), FL2FXCONST_DBL(0.03125f)),
       MakeDpk(FL2FXCONST_DBL(0.125f), FL2FXCONST_DBL(0.25f)),
       MakeDpk(FL2FXCONST_DBL(0.25f), FL2FXCONST_DBL(0.125f))},
  }};
  const std::array<const FIXP_DPK*, 2> rows = {matrix[0].data(),
                                               matrix[1].data()};
  int expectedScale = 0;
  int actualScale = 0;

  const auto expected = sumUpCplxPow2(
      &matrix[1][1], SUM_UP_STATIC_SCALE, 0, &expectedScale, 2);
  const auto actual =
      sumUpCplxPow2Dim2(rows.data(), SUM_UP_STATIC_SCALE, 0, &actualScale, 1,
                        2, 1, 3);

  EXPECT_EQ(actualScale, expectedScale);
  EXPECT_EQ(actual, expected);
}

TEST(SacencVectorFunctionsTest, SumUpCplxPow2Dim2SupportsDynamicNegativeScaling) {
  const std::array<std::array<FIXP_DPK, 2>, 2> matrix = {{
      {MakeDpk(FL2FXCONST_DBL(0.03125f), FL2FXCONST_DBL(0.015625f)),
       MakeDpk(FL2FXCONST_DBL(0.0625f), FL2FXCONST_DBL(0.03125f))},
      {MakeDpk(FL2FXCONST_DBL(0.125f), FL2FXCONST_DBL(0.0625f)),
       MakeDpk(FL2FXCONST_DBL(0.25f), FL2FXCONST_DBL(0.125f))},
  }};
  const std::array<const FIXP_DPK*, 2> rows = {matrix[0].data(),
                                               matrix[1].data()};
  int expectedScale = 0;
  int actualScale = 0;
  const auto expected = ReferenceSumUpCplxPow2(&matrix[0][0], SUM_UP_DYNAMIC_SCALE,
                                               -2, &expectedScale, 4);
  const auto actual = sumUpCplxPow2Dim2(rows.data(), SUM_UP_DYNAMIC_SCALE, -2,
                                        &actualScale, 0, 2, 0, 2);

  EXPECT_EQ(actualScale, expectedScale);
  EXPECT_EQ(actual, expected);
}

TEST(SacencVectorFunctionsTest, CopyCplxVecPreservesComplexSamples) {
  const std::array<FIXP_DPK, 3> source = {
      MakeDpk(FL2FXCONST_DBL(0.125f), FL2FXCONST_DBL(-0.25f)),
      MakeDpk(FL2FXCONST_DBL(-0.0625f), FL2FXCONST_DBL(0.5f)),
      MakeDpk(FL2FXCONST_DBL(0.0f), FL2FXCONST_DBL(0.125f)),
  };
  std::array<FIXP_DPK, 3> destination = {};

  copyCplxVec(destination.data(), source.data(), static_cast<int>(source.size()));

  for (size_t i = 0; i < source.size(); ++i) {
    EXPECT_EQ(destination[i].v.re, source[i].v.re);
    EXPECT_EQ(destination[i].v.im, source[i].v.im);
  }
}

TEST(SacencVectorFunctionsTest, SetCplxVecAssignsBothParts) {
  std::array<FIXP_DPK, 2> values = {};

  setCplxVec(values.data(), FL2FXCONST_DBL(0.25f),
             static_cast<int>(values.size()));

  for (const auto& value : values) {
    EXPECT_EQ(value.v.re, FL2FXCONST_DBL(0.25f));
    EXPECT_EQ(value.v.im, FL2FXCONST_DBL(0.25f));
  }
}

TEST(SacencVectorFunctionsTest, ScalarProductHandlesEveryScaleSignCombination) {
  const std::array<std::array<FIXP_DPK, 2>, 2> x = {{
      {MakeDpk(FL2FXCONST_DBL(0.125f), FL2FXCONST_DBL(0.0625f)),
       MakeDpk(FL2FXCONST_DBL(0.25f), FL2FXCONST_DBL(-0.125f))},
      {MakeDpk(FL2FXCONST_DBL(0.0625f), FL2FXCONST_DBL(0.125f)),
       MakeDpk(FL2FXCONST_DBL(-0.125f), FL2FXCONST_DBL(0.25f))},
  }};
  const std::array<std::array<FIXP_DPK, 2>, 2> y = {{
      {MakeDpk(FL2FXCONST_DBL(0.25f), FL2FXCONST_DBL(0.125f)),
       MakeDpk(FL2FXCONST_DBL(0.125f), FL2FXCONST_DBL(0.25f))},
      {MakeDpk(FL2FXCONST_DBL(-0.125f), FL2FXCONST_DBL(0.125f)),
       MakeDpk(FL2FXCONST_DBL(0.25f), FL2FXCONST_DBL(-0.0625f))},
  }};
  const std::array<const FIXP_DPK*, 2> xRows = {x[0].data(), x[1].data()};
  const std::array<const FIXP_DPK*, 2> yRows = {y[0].data(), y[1].data()};
  const std::array<std::pair<int, int>, 4> scales = {
      std::pair<int, int>{-1, -2},
      {1, 2},
      {-1, 2},
      {2, -1},
  };

  for (const auto& scalePair : scales) {
    FIXP_DPK expected = {};
    FIXP_DPK actual = {};
    int expectedScale = 0;
    int actualScale = 0;
    const int scaleX = scalePair.first;
    const int scaleY = scalePair.second;

    expected = ReferenceScalarProduct(xRows.data(), yRows.data(), scaleX, scaleY,
                                      &expectedScale, 0, 2, 0, 2);
    cplx_cplxScalarProduct(&actual, xRows.data(), yRows.data(), scaleX, scaleY,
                           &actualScale, 0, 2, 0, 2);

    EXPECT_EQ(actualScale, expectedScale);
    EXPECT_EQ(actual.v.re, expected.v.re);
    EXPECT_EQ(actual.v.im, expected.v.im);
  }
}

TEST(SacencVectorFunctionsTest, ScalarProductHandlesPositiveNegativeScaleBranch) {
  const std::array<std::array<FIXP_DPK, 1>, 1> x = {{
      {MakeDpk(FL2FXCONST_DBL(0.25f), FL2FXCONST_DBL(0.125f))},
  }};
  const std::array<std::array<FIXP_DPK, 1>, 1> y = {{
      {MakeDpk(FL2FXCONST_DBL(0.125f), FL2FXCONST_DBL(0.25f))},
  }};
  const std::array<const FIXP_DPK*, 1> xRows = {x[0].data()};
  const std::array<const FIXP_DPK*, 1> yRows = {y[0].data()};
  FIXP_DPK expected = {};
  FIXP_DPK actual = {};
  int expectedScale = 0;
  int actualScale = 0;

  expected = ReferenceScalarProduct(xRows.data(), yRows.data(), 1, -2,
                                    &expectedScale, 0, 1, 0, 1);
  cplx_cplxScalarProduct(&actual, xRows.data(), yRows.data(), 1, -2,
                         &actualScale, 0, 1, 0, 1);

  EXPECT_EQ(actualScale, expectedScale);
  EXPECT_EQ(actual.v.re, expected.v.re);
  EXPECT_EQ(actual.v.im, expected.v.im);
}

TEST(SacencVectorFunctionsTest, CalcCorrelationVecUsesFiniteAndFallbackPaths) {
  const std::array<FIXP_DBL, 2> pr12 = {FL2FXCONST_DBL(0.25f),
                                        FL2FXCONST_DBL(0.5f)};
  const std::array<FIXP_DBL, 2> p1 = {FL2FXCONST_DBL(0.5f),
                                      FL2FXCONST_DBL(0.0f)};
  const std::array<FIXP_DBL, 2> p2 = {FL2FXCONST_DBL(0.5f),
                                      FL2FXCONST_DBL(0.5f)};
  std::array<FIXP_DBL, 2> correlation = {};

  FDKcalcCorrelationVec(correlation.data(), pr12.data(), p1.data(), p2.data(),
                        static_cast<int>(correlation.size()));

  EXPECT_NE(correlation[0], static_cast<FIXP_DBL>(MAXVAL_DBL));
  EXPECT_EQ(correlation[1], static_cast<FIXP_DBL>(MAXVAL_DBL));
}

TEST(SacencVectorFunctionsTest, CalcCoherenceVecUsesShiftAndFallbackPaths) {
  const std::array<FIXP_DBL, 2> p12r = {FL2FXCONST_DBL(0.25f),
                                        FL2FXCONST_DBL(0.125f)};
  const std::array<FIXP_DBL, 2> p12i = {FL2FXCONST_DBL(0.125f),
                                        FL2FXCONST_DBL(0.125f)};
  const std::array<FIXP_DBL, 2> p1 = {FL2FXCONST_DBL(0.5f),
                                      FL2FXCONST_DBL(0.0f)};
  const std::array<FIXP_DBL, 2> p2 = {FL2FXCONST_DBL(0.5f),
                                      FL2FXCONST_DBL(0.5f)};
  std::array<FIXP_DBL, 2> coherence = {};

  calcCoherenceVec(coherence.data(), p12r.data(), p12i.data(), p1.data(),
                   p2.data(), -3, 1, static_cast<int>(coherence.size()));

  EXPECT_NE(coherence[0], static_cast<FIXP_DBL>(MAXVAL_DBL));
  EXPECT_EQ(coherence[1], static_cast<FIXP_DBL>(MAXVAL_DBL));
}

TEST(SacencVectorFunctionsTest, CalcCoherenceVecSaturatesOnNonNegativeShiftPath) {
  const std::array<FIXP_DBL, 1> p12r = {FL2FXCONST_DBL(0.25f)};
  const std::array<FIXP_DBL, 1> p12i = {FL2FXCONST_DBL(0.125f)};
  const std::array<FIXP_DBL, 1> p1 = {FL2FXCONST_DBL(0.5f)};
  const std::array<FIXP_DBL, 1> p2 = {FL2FXCONST_DBL(0.5f)};
  std::array<FIXP_DBL, 1> coherence = {};

  calcCoherenceVec(coherence.data(), p12r.data(), p12i.data(), p1.data(),
                   p2.data(), 3, 0, 1);

  EXPECT_EQ(coherence[0], static_cast<FIXP_DBL>(MAXVAL_DBL));
}

TEST(SacencVectorFunctionsTest, AddWeightedCplxVecCombinesSelectedBandsAndUpdatesScale) {
  std::array<std::array<FIXP_DPK, 3>, 3> z = {};
  const std::array<std::array<FIXP_DPK, 3>, 3> x = {{
      {MakeDpk(FL2FXCONST_DBL(0.125f), FL2FXCONST_DBL(0.0625f)),
       MakeDpk(FL2FXCONST_DBL(0.25f), FL2FXCONST_DBL(0.125f)),
       MakeDpk(FL2FXCONST_DBL(0.5f), FL2FXCONST_DBL(0.25f))},
      {MakeDpk(FL2FXCONST_DBL(0.0625f), FL2FXCONST_DBL(0.125f)),
       MakeDpk(FL2FXCONST_DBL(0.125f), FL2FXCONST_DBL(0.25f)),
       MakeDpk(FL2FXCONST_DBL(0.25f), FL2FXCONST_DBL(0.5f))},
      {MakeDpk(FL2FXCONST_DBL(0.25f), FL2FXCONST_DBL(0.0625f)),
       MakeDpk(FL2FXCONST_DBL(0.125f), FL2FXCONST_DBL(0.125f)),
       MakeDpk(FL2FXCONST_DBL(0.0625f), FL2FXCONST_DBL(0.25f))},
  }};
  const std::array<std::array<FIXP_DPK, 3>, 3> y = {{
      {MakeDpk(FL2FXCONST_DBL(0.25f), FL2FXCONST_DBL(0.125f)),
       MakeDpk(FL2FXCONST_DBL(0.125f), FL2FXCONST_DBL(0.0625f)),
       MakeDpk(FL2FXCONST_DBL(0.0625f), FL2FXCONST_DBL(0.125f))},
      {MakeDpk(FL2FXCONST_DBL(0.5f), FL2FXCONST_DBL(0.25f)),
       MakeDpk(FL2FXCONST_DBL(0.25f), FL2FXCONST_DBL(0.125f)),
       MakeDpk(FL2FXCONST_DBL(0.125f), FL2FXCONST_DBL(0.0625f))},
      {MakeDpk(FL2FXCONST_DBL(0.125f), FL2FXCONST_DBL(0.25f)),
       MakeDpk(FL2FXCONST_DBL(0.0625f), FL2FXCONST_DBL(0.125f)),
       MakeDpk(FL2FXCONST_DBL(0.25f), FL2FXCONST_DBL(0.5f))},
  }};
  const std::array<FIXP_DPK*, 3> zBands = {z[0].data(), z[1].data(),
                                           z[2].data()};
  const std::array<const FIXP_DPK*, 3> xBands = {x[0].data(), x[1].data(),
                                                 x[2].data()};
  const std::array<const FIXP_DPK*, 3> yBands = {y[0].data(), y[1].data(),
                                                 y[2].data()};
  const std::array<FIXP_DBL, 2> a = {FL2FXCONST_DBL(0.5f),
                                     FL2FXCONST_DBL(0.25f)};
  const std::array<FIXP_DBL, 2> b = {FL2FXCONST_DBL(0.25f),
                                     FL2FXCONST_DBL(0.5f)};
  const std::array<UCHAR, 2> offsets = {1, 3};
  int scaleCh1 = 1;

  addWeightedCplxVec(zBands.data(), a.data(), xBands.data(), b.data(),
                     yBands.data(), 0, &scaleCh1, -1, offsets.data(),
                     static_cast<int>(offsets.size()), 3, 1);

  EXPECT_EQ(scaleCh1, 1);
  EXPECT_EQ(z[0][0].v.re, 0);
  EXPECT_EQ(z[0][1].v.re,
            (fMultDiv2(a[0], x[0][1].v.re) + (fMultDiv2(b[0], y[0][1].v.re) >> 2))
                << 1);
  EXPECT_EQ(z[2][2].v.im,
            ((fMultDiv2(a[1], x[2][2].v.im)) +
             (fMultDiv2(b[1], y[2][2].v.im) >> 2))
                << 1);
}

TEST(SacencVectorFunctionsTest, CalcPbScaleFactorReturnsPerBandHeadroom) {
  const std::array<std::array<FIXP_DPK, 3>, 2> grid = {{
      {MakeDpk(FL2FXCONST_DBL(0.125f), FL2FXCONST_DBL(0.0625f)),
       MakeDpk(FL2FXCONST_DBL(0.25f), FL2FXCONST_DBL(0.125f)),
       MakeDpk(FL2FXCONST_DBL(0.5f), FL2FXCONST_DBL(0.25f))},
      {MakeDpk(FL2FXCONST_DBL(0.0625f), FL2FXCONST_DBL(0.125f)),
       MakeDpk(FL2FXCONST_DBL(0.125f), FL2FXCONST_DBL(0.25f)),
       MakeDpk(FL2FXCONST_DBL(0.25f), FL2FXCONST_DBL(0.5f))},
  }};
  const std::array<const FIXP_DPK*, 2> rows = {grid[0].data(), grid[1].data()};
  const std::array<UCHAR, 2> offsets = {1, 3};
  std::array<INT, 2> scaleFactors = {};

  FDKcalcPbScaleFactor(rows.data(), offsets.data(), scaleFactors.data(), 0, 2,
                       static_cast<int>(offsets.size()));

  EXPECT_EQ(scaleFactors[0], -fixMax(0, CntLeadingZeros(FL2FXCONST_DBL(0.125f)) - 1));
  EXPECT_EQ(scaleFactors[1], -fixMax(0, CntLeadingZeros(FL2FXCONST_DBL(0.5f)) - 1));
}

TEST(SacencVectorFunctionsTest, CalcScaleFactorHandlesSilenceAndActiveInputs) {
  const std::array<FIXP_DBL, 3> x = {FL2FXCONST_DBL(0.0f), FL2FXCONST_DBL(0.0f),
                                     FL2FXCONST_DBL(0.0f)};
  const std::array<FIXP_DBL, 3> y = {FL2FXCONST_DBL(0.125f),
                                     FL2FXCONST_DBL(0.25f),
                                     FL2FXCONST_DBL(0.0625f)};

  EXPECT_EQ(FDKcalcScaleFactor(x.data(), nullptr, static_cast<int>(x.size())),
            -(DFRACT_BITS - 1));
  EXPECT_EQ(FDKcalcScaleFactor(nullptr, y.data(), static_cast<int>(y.size())),
            -CountLeadingBits(FL2FXCONST_DBL(0.25f)));
}

TEST(SacencVectorFunctionsTest, CalcScaleFactorDpkAggregatesBandRange) {
  const std::array<FIXP_DPK, 4> values = {
      MakeDpk(FL2FXCONST_DBL(0.0625f), FL2FXCONST_DBL(0.125f)),
      MakeDpk(FL2FXCONST_DBL(0.25f), FL2FXCONST_DBL(0.0625f)),
      MakeDpk(FL2FXCONST_DBL(0.5f), FL2FXCONST_DBL(0.25f)),
      MakeDpk(FL2FXCONST_DBL(0.125f), FL2FXCONST_DBL(0.0625f)),
  };

  EXPECT_EQ(FDKcalcScaleFactorDPK(values.data(), 1, static_cast<int>(values.size())),
            -fixMax(0, CntLeadingZeros(FL2FXCONST_DBL(0.5f)) - 1));
}
