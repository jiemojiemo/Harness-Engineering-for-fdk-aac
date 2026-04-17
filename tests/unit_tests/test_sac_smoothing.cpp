#include <array>

#include <gtest/gtest.h>

#include "sac_dec.h"
#include "sac_rom.h"
#include "sac_smoothing.h"

namespace {

constexpr int kParameterSets = 2;
constexpr int kBands = 3;
constexpr int kRows = 2;
constexpr int kVChannels = 2;

struct SmoothingFixture {
  spatialDec decoder{};
  SMOOTHING_STATE state{};
  SPATIAL_BS_FRAME frame{};
  LOSSLESSDATA lossless = {};

  std::array<int, kParameterSets> smgTime = {};
  std::array<std::array<UCHAR, kBands>, kParameterSets> smgFlags = {};
  std::array<UCHAR*, kParameterSets> smgFlagPtrs = {};

  std::array<std::array<std::array<FIXP_DBL, kBands>, kVChannels>, kRows>
      m2Real = {};
  std::array<std::array<std::array<FIXP_DBL, kBands>, kVChannels>, kRows>
      m2Imag = {};
  std::array<std::array<std::array<FIXP_DBL, kBands>, kVChannels>, kRows>
      m2RealPrev = {};
  std::array<std::array<std::array<FIXP_DBL, kBands>, kVChannels>, kRows>
      m2ImagPrev = {};

  std::array<std::array<FIXP_DBL*, kVChannels>, kRows> m2RealBandPtrs = {};
  std::array<std::array<FIXP_DBL*, kVChannels>, kRows> m2ImagBandPtrs = {};
  std::array<std::array<FIXP_DBL*, kVChannels>, kRows> m2RealPrevBandPtrs = {};
  std::array<std::array<FIXP_DBL*, kVChannels>, kRows> m2ImagPrevBandPtrs = {};

  std::array<FIXP_DBL**, kRows> m2RealRowPtrs = {};
  std::array<FIXP_DBL**, kRows> m2ImagRowPtrs = {};
  std::array<FIXP_DBL**, kRows> m2RealPrevRowPtrs = {};
  std::array<FIXP_DBL**, kRows> m2ImagPrevRowPtrs = {};

  SmoothingFixture() {
    decoder.smoothState = &state;
    decoder.timeSlots = 8;
    decoder.numParameterBands = kBands;
    decoder.numM2rows = kRows;
    decoder.numVChannels = kVChannels;
    decoder.numOttBoxes = 1;
    decoder.smgTime = smgTime.data();
    frame.IPDLosslessData = &lossless;

    for (int ps = 0; ps < kParameterSets; ++ps) {
      smgFlagPtrs[ps] = smgFlags[ps].data();
    }
    decoder.smgData = smgFlagPtrs.data();

    for (int row = 0; row < kRows; ++row) {
      for (int col = 0; col < kVChannels; ++col) {
        m2RealBandPtrs[row][col] = m2Real[row][col].data();
        m2ImagBandPtrs[row][col] = m2Imag[row][col].data();
        m2RealPrevBandPtrs[row][col] = m2RealPrev[row][col].data();
        m2ImagPrevBandPtrs[row][col] = m2ImagPrev[row][col].data();
      }
      m2RealRowPtrs[row] = m2RealBandPtrs[row].data();
      m2ImagRowPtrs[row] = m2ImagBandPtrs[row].data();
      m2RealPrevRowPtrs[row] = m2RealPrevBandPtrs[row].data();
      m2ImagPrevRowPtrs[row] = m2ImagPrevBandPtrs[row].data();
    }

    decoder.M2Real__FDK = m2RealRowPtrs.data();
    decoder.M2Imag__FDK = m2ImagRowPtrs.data();
    decoder.M2RealPrev__FDK = m2RealPrevRowPtrs.data();
    decoder.M2ImagPrev__FDK = m2ImagPrevRowPtrs.data();
  }
};

FIXP_DBL WrapToTwoPi(FIXP_DBL phase) {
  while (phase > (PI__IPD << 1)) {
    phase -= PI__IPD << 1;
  }
  while (phase < (FIXP_DBL)0) {
    phase += PI__IPD << 1;
  }
  return phase;
}

TEST(InitParameterSmoothingTest, ResetsPreviousParameterSlot) {
  SmoothingFixture fixture;
  fixture.state.prevParamSlot = 7;

  initParameterSmoothing(&fixture.decoder);

  EXPECT_EQ(fixture.state.prevParamSlot, 0);
}

TEST(SpatialDecSmoothM1andM2Test,
     SkipsResidualBandsAndLeavesImaginaryPartWhenPhaseCodingIsDisabled) {
  SmoothingFixture fixture;
  fixture.decoder.residualCoding = 1;
  fixture.decoder.residualBands[0] = 1;
  fixture.decoder.phaseCoding = 0;
  fixture.state.prevParamSlot = 1;
  fixture.smgTime[0] = 2;
  fixture.frame.paramSlot[0] = 3;
  fixture.smgFlags[0][0] = 1;
  fixture.smgFlags[0][1] = 1;
  fixture.smgFlags[0][2] = 0;

  fixture.m2Real[0][0][0] = FL2FXCONST_DBL(0.75f);
  fixture.m2RealPrev[0][0][0] = FL2FXCONST_DBL(0.25f);
  fixture.m2Real[0][0][1] = FL2FXCONST_DBL(0.75f);
  fixture.m2RealPrev[0][0][1] = FL2FXCONST_DBL(0.25f);
  fixture.m2Imag[0][0][1] = FL2FXCONST_DBL(0.125f);
  fixture.m2ImagPrev[0][0][1] = FL2FXCONST_DBL(0.5f);

  SpatialDecSmoothM1andM2(&fixture.decoder, &fixture.frame, 0);

  EXPECT_EQ(fixture.m2Real[0][0][0], FL2FXCONST_DBL(0.75f));
  EXPECT_GT(fixture.m2Real[0][0][1], FL2FXCONST_DBL(0.7f));
  EXPECT_EQ(fixture.m2Imag[0][0][1], FL2FXCONST_DBL(0.125f));
  EXPECT_EQ(fixture.state.prevParamSlot, 3);
}

TEST(SpatialDecSmoothM1andM2Test,
     WrapsPreviousSlotAndBlendsRealAndImaginaryMatricesForEnabledBands) {
  SmoothingFixture fixture;
  fixture.decoder.phaseCoding = 3;
  fixture.state.prevParamSlot = 6;
  fixture.smgTime[0] = 6;
  fixture.frame.paramSlot[0] = 1;
  fixture.smgFlags[0][0] = 1;
  fixture.smgFlags[0][1] = 0;

  fixture.m2Real[0][0][0] = FL2FXCONST_DBL(0.75f);
  fixture.m2RealPrev[0][0][0] = FL2FXCONST_DBL(0.25f);
  fixture.m2Imag[0][0][0] = FL2FXCONST_DBL(0.625f);
  fixture.m2ImagPrev[0][0][0] = FL2FXCONST_DBL(0.125f);
  fixture.m2Real[0][0][1] = FL2FXCONST_DBL(0.5f);
  fixture.m2Imag[0][0][1] = FL2FXCONST_DBL(0.375f);

  SpatialDecSmoothM1andM2(&fixture.decoder, &fixture.frame, 0);

  EXPECT_GT(fixture.m2Real[0][0][0], FL2FXCONST_DBL(0.25f));
  EXPECT_LT(fixture.m2Real[0][0][0], FL2FXCONST_DBL(0.75f));
  EXPECT_GT(fixture.m2Imag[0][0][0], FL2FXCONST_DBL(0.125f));
  EXPECT_LT(fixture.m2Imag[0][0][0], FL2FXCONST_DBL(0.625f));
  EXPECT_EQ(fixture.m2Real[0][0][1], FL2FXCONST_DBL(0.5f));
  EXPECT_EQ(fixture.m2Imag[0][0][1], FL2FXCONST_DBL(0.375f));
  EXPECT_EQ(fixture.state.prevParamSlot, 1);
}

TEST(SpatialDecSmoothM1andM2Test,
     KeepsPreviousValuesWhenDeltaRoundsDownToZeroAndTracksLargestResidualBand) {
  SmoothingFixture fixture;
  fixture.decoder.residualCoding = 1;
  fixture.decoder.numOttBoxes = 2;
  fixture.decoder.residualBands[0] = 2;
  fixture.decoder.residualBands[1] = 1;
  fixture.decoder.phaseCoding = 3;
  fixture.state.prevParamSlot = 0;
  fixture.smgTime[0] = 0x7fffffff;
  fixture.frame.paramSlot[0] = 1;
  fixture.smgFlags[0][0] = 1;
  fixture.smgFlags[0][1] = 1;
  fixture.smgFlags[0][2] = 1;

  fixture.m2Real[0][0][2] = FL2FXCONST_DBL(0.75f);
  fixture.m2RealPrev[0][0][2] = FL2FXCONST_DBL(0.25f);
  fixture.m2Imag[0][0][2] = FL2FXCONST_DBL(0.625f);
  fixture.m2ImagPrev[0][0][2] = FL2FXCONST_DBL(0.125f);
  const FIXP_DBL residualBandRealBefore = fixture.m2Real[0][0][2];
  const FIXP_DBL residualBandImagBefore = fixture.m2Imag[0][0][2];

  SpatialDecSmoothM1andM2(&fixture.decoder, &fixture.frame, 0);

  EXPECT_EQ(fixture.m2Real[0][0][0], (FIXP_DBL)0);
  EXPECT_EQ(fixture.m2Real[0][0][1], (FIXP_DBL)0);
  EXPECT_NE(fixture.m2Real[0][0][2], residualBandRealBefore);
  EXPECT_NE(fixture.m2Imag[0][0][2], residualBandImagBefore);
  EXPECT_EQ(fixture.state.prevParamSlot, 1);
}

TEST(SpatialDecSmoothOPDTest, CopiesCurrentPhasesWhenSmoothingIsDisabled) {
  SmoothingFixture fixture;
  fixture.frame.OpdSmoothingMode = 0;
  fixture.decoder.numParameterBands = 2;
  fixture.decoder.PhaseLeft__FDK[0] = FL2FXCONST_DBL(0.25f);
  fixture.decoder.PhaseLeft__FDK[1] = FL2FXCONST_DBL(0.75f);
  fixture.decoder.PhaseRight__FDK[0] = FL2FXCONST_DBL(1.0f);
  fixture.decoder.PhaseRight__FDK[1] = FL2FXCONST_DBL(1.5f);
  fixture.state.opdLeftState__FDK[0] = FL2FXCONST_DBL(1.25f);
  fixture.state.opdRightState__FDK[1] = FL2FXCONST_DBL(1.75f);

  SpatialDecSmoothOPD(&fixture.decoder, &fixture.frame, 0);

  EXPECT_EQ(fixture.state.opdLeftState__FDK[0], FL2FXCONST_DBL(0.25f));
  EXPECT_EQ(fixture.state.opdLeftState__FDK[1], FL2FXCONST_DBL(0.75f));
  EXPECT_EQ(fixture.state.opdRightState__FDK[0], FL2FXCONST_DBL(1.0f));
  EXPECT_EQ(fixture.state.opdRightState__FDK[1], FL2FXCONST_DBL(1.5f));
}

TEST(SpatialDecSmoothOPDTest,
     SnapsToWrappedCurrentPhaseWhenLargeDifferenceExceedsThreshold) {
  SmoothingFixture fixture;
  fixture.frame.OpdSmoothingMode = 1;
  fixture.decoder.numParameterBands = 1;
  fixture.frame.paramSlot[0] = 0;
  fixture.decoder.PhaseLeft__FDK[0] = PI__IPD * 3;
  fixture.decoder.PhaseRight__FDK[0] = -(PI__IPD + (PI__IPD >> 1));

  SpatialDecSmoothOPD(&fixture.decoder, &fixture.frame, 0);

  const FIXP_DBL expectedLeft = WrapToTwoPi(PI__IPD * 3);
  const FIXP_DBL expectedRight =
      WrapToTwoPi(-(PI__IPD + (PI__IPD >> 1)));
  EXPECT_EQ(fixture.state.opdLeftState__FDK[0], expectedLeft);
  EXPECT_EQ(fixture.state.opdRightState__FDK[0], expectedRight);
  EXPECT_EQ(fixture.decoder.PhaseLeft__FDK[0], expectedLeft);
  EXPECT_EQ(fixture.decoder.PhaseRight__FDK[0], expectedRight);
}

TEST(SpatialDecSmoothOPDTest,
     UsesPreviousParameterSetDistanceAndNormalizesBlendedStateIntoRange) {
  SmoothingFixture fixture;
  fixture.frame.OpdSmoothingMode = 1;
  fixture.decoder.numParameterBands = 1;
  fixture.frame.paramSlot[0] = 0;
  fixture.frame.paramSlot[1] = 128;
  fixture.state.opdLeftState__FDK[0] = (PI__IPD << 1) + FL2FXCONST_DBL(0.25f);
  fixture.state.opdRightState__FDK[0] = -FL2FXCONST_DBL(0.25f);
  fixture.decoder.PhaseLeft__FDK[0] = fixture.state.opdLeftState__FDK[0];
  fixture.decoder.PhaseRight__FDK[0] = fixture.state.opdRightState__FDK[0];
  const FIXP_DBL initialLeft = fixture.state.opdLeftState__FDK[0];
  const FIXP_DBL initialRight = fixture.state.opdRightState__FDK[0];
  fixture.frame.IPDLosslessData[0].bsQuantCoarseXXX[1] = 1;

  SpatialDecSmoothOPD(&fixture.decoder, &fixture.frame, 1);

  EXPECT_NE(fixture.state.opdLeftState__FDK[0], initialLeft);
  EXPECT_NE(fixture.state.opdRightState__FDK[0], initialRight);
  EXPECT_GE(fixture.state.opdLeftState__FDK[0], (FIXP_DBL)0);
  EXPECT_GE(fixture.state.opdRightState__FDK[0], (FIXP_DBL)0);
  EXPECT_LE(fixture.state.opdLeftState__FDK[0], PI__IPD << 1);
  EXPECT_LE(fixture.state.opdRightState__FDK[0], PI__IPD << 1);
  EXPECT_EQ(fixture.decoder.PhaseLeft__FDK[0], fixture.state.opdLeftState__FDK[0]);
  EXPECT_EQ(fixture.decoder.PhaseRight__FDK[0],
            fixture.state.opdRightState__FDK[0]);
}

TEST(SpatialDecSmoothOPDTest,
     NormalizesStoredAnglesWhenLaterParameterSetHasZeroSlotDistance) {
  SmoothingFixture fixture;
  fixture.frame.OpdSmoothingMode = 1;
  fixture.decoder.numParameterBands = 1;
  fixture.frame.paramSlot[0] = 2;
  fixture.frame.paramSlot[1] = 2;
  fixture.state.opdLeftState__FDK[0] = (PI__IPD << 1) + FL2FXCONST_DBL(0.25f);
  fixture.state.opdRightState__FDK[0] = -FL2FXCONST_DBL(0.25f);
  fixture.decoder.PhaseLeft__FDK[0] = fixture.state.opdLeftState__FDK[0];
  fixture.decoder.PhaseRight__FDK[0] = fixture.state.opdRightState__FDK[0];
  const FIXP_DBL initialLeft = fixture.state.opdLeftState__FDK[0];
  const FIXP_DBL initialRight = fixture.state.opdRightState__FDK[0];

  SpatialDecSmoothOPD(&fixture.decoder, &fixture.frame, 1);

  EXPECT_NE(fixture.state.opdLeftState__FDK[0], initialLeft);
  EXPECT_NE(fixture.state.opdRightState__FDK[0], initialRight);
  EXPECT_GE(fixture.state.opdLeftState__FDK[0], (FIXP_DBL)0);
  EXPECT_GE(fixture.state.opdRightState__FDK[0], (FIXP_DBL)0);
  EXPECT_LE(fixture.state.opdLeftState__FDK[0], PI__IPD << 1);
  EXPECT_LE(fixture.state.opdRightState__FDK[0], PI__IPD << 1);
  EXPECT_EQ(fixture.decoder.PhaseLeft__FDK[0], fixture.state.opdLeftState__FDK[0]);
  EXPECT_EQ(fixture.decoder.PhaseRight__FDK[0],
            fixture.state.opdRightState__FDK[0]);
}

}  // namespace
