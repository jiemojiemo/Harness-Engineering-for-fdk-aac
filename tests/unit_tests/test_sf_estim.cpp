#include <gtest/gtest.h>

#include "sf_estim.h"

#define FDKaacEnc_CalcFormFactor FDKaacEnc_CalcFormFactor_for_test
#define FDKaacEnc_EstimateScaleFactors FDKaacEnc_EstimateScaleFactors_for_test
#include "../../libAACenc/src/sf_estim.cpp"
#undef FDKaacEnc_CalcFormFactor
#undef FDKaacEnc_EstimateScaleFactors

namespace {

constexpr FIXP_DBL kQuarterAmplitudeFormFactor = (FIXP_DBL)-167772163;
constexpr FIXP_DBL kSixteenthAmplitudeFormFactor = (FIXP_DBL)-201326598;

void ConfigureContiguousBands(PSY_OUT_CHANNEL *psyOut, INT sfbCnt,
                              INT maxSfbPerGroup, INT width) {
  psyOut->sfbCnt = sfbCnt;
  psyOut->sfbPerGroup = sfbCnt;
  psyOut->maxSfbPerGroup = maxSfbPerGroup;
  for (INT band = 0; band <= sfbCnt; ++band) {
    psyOut->sfbOffsets[band] = band * width;
  }
}

}  // namespace

TEST(FDKaacEncCalcFormFactorTest,
     CalculatesActiveBandsAndMarksUnusedBands) {
  QC_OUT_CHANNEL qcOut = {};
  PSY_OUT_CHANNEL psyOut = {};
  QC_OUT_CHANNEL *qcChannels[2] = {&qcOut, nullptr};
  PSY_OUT_CHANNEL *psyChannels[2] = {&psyOut, nullptr};
  ConfigureContiguousBands(&psyOut, 4, 2, 4);
  psyOut.mdctSpectrum = qcOut.mdctSpectrum;
  for (int line = 0; line < 4; ++line) {
    qcOut.mdctSpectrum[line] = FL2FXCONST_DBL(0.25f);
  }
  for (int line = 4; line < 8; ++line) {
    qcOut.mdctSpectrum[line] = FL2FXCONST_DBL(0.0625f);
  }

  FDKaacEnc_CalcFormFactor(qcChannels, psyChannels, 1);

  EXPECT_EQ(qcOut.sfbFormFactorLdData[0], kQuarterAmplitudeFormFactor);
  EXPECT_EQ(qcOut.sfbFormFactorLdData[1], kSixteenthAmplitudeFormFactor);
  EXPECT_EQ(qcOut.sfbFormFactorLdData[2], (FIXP_DBL)FDK_INT_MIN);
  EXPECT_EQ(qcOut.sfbFormFactorLdData[3], (FIXP_DBL)FDK_INT_MIN);
}

TEST(FDKaacEncEstimateScaleFactorsTest,
     ClearsSpectrumWhenNoBandExceedsThreshold) {
  QC_OUT_CHANNEL qcOut = {};
  PSY_OUT_CHANNEL psyOut = {};
  QC_OUT_CHANNEL *qcChannels[2] = {&qcOut, nullptr};
  PSY_OUT_CHANNEL *psyChannels[2] = {&psyOut, nullptr};
  ConfigureContiguousBands(&psyOut, 2, 2, 4);
  for (int line = 0; line < 8; ++line) {
    qcOut.mdctSpectrum[line] = FL2FXCONST_DBL(0.125f);
  }

  FDKaacEnc_EstimateScaleFactors(psyChannels, qcChannels, 0, 0, 1);

  EXPECT_EQ(qcOut.globalGain, 0);
  EXPECT_EQ(qcOut.scf[0], 0);
  EXPECT_EQ(qcOut.scf[1], 0);
  for (int line = 0; line < 8; ++line) {
    EXPECT_EQ(qcOut.mdctSpectrum[line], (FIXP_DBL)0);
  }
}

TEST(FDKaacEncRelevantLinesTest, CalculatesOnlyBandsAboveThreshold) {
  FIXP_DBL formFactor[MAX_GROUPED_SFB] = {};
  FIXP_DBL energy[MAX_GROUPED_SFB] = {};
  FIXP_DBL threshold[MAX_GROUPED_SFB] = {};
  FIXP_DBL relevantLines[MAX_GROUPED_SFB] = {};
  INT offsets[MAX_GROUPED_SFB + 1] = {};
  offsets[0] = 0;
  offsets[1] = 4;
  offsets[2] = 8;
  formFactor[0] = FL2FXCONST_DBL(-0.25f);
  formFactor[1] = FL2FXCONST_DBL(-0.25f);
  energy[0] = FL2FXCONST_DBL(0.5f);
  threshold[0] = FL2FXCONST_DBL(0.25f);
  energy[1] = FL2FXCONST_DBL(0.125f);
  threshold[1] = FL2FXCONST_DBL(0.25f);
  relevantLines[0] = FL2FXCONST_DBL(1.0f);
  relevantLines[1] = FL2FXCONST_DBL(1.0f);

  FDKaacEnc_calcSfbRelevantLines(formFactor, energy, threshold, offsets, 2, 2,
                                 2, relevantLines);

  EXPECT_NE(relevantLines[0], (FIXP_DBL)0);
  EXPECT_EQ(relevantLines[1], (FIXP_DBL)0);
}

TEST(FDKaacEncSingleSpecPeTest, UsesBothRatioBranches) {
  const FIXP_DBL nLines = FL2FXCONST_DBL(0.5f);

  const FIXP_DBL lowRatio =
      FDKaacEnc_calcSingleSpecPe(0, FL2FXCONST_DBL(0.0f), nLines);
  const FIXP_DBL highRatio =
      FDKaacEnc_calcSingleSpecPe(0, FL2FXCONST_DBL(0.25f), nLines);

  EXPECT_GT(lowRatio, (FIXP_DBL)0);
  EXPECT_GT(highRatio, lowRatio);
}

TEST(FDKaacEncScfBitsDiffTest, CountsNeighborAndInteriorChanges) {
  INT oldScf[MAX_GROUPED_SFB] = {};
  INT newScf[MAX_GROUPED_SFB] = {};
  for (int i = 0; i < MAX_GROUPED_SFB; ++i) {
    oldScf[i] = FDK_INT_MIN;
    newScf[i] = FDK_INT_MIN;
  }
  oldScf[0] = 10;
  oldScf[2] = 20;
  oldScf[4] = 30;
  newScf[0] = 10;
  newScf[2] = 60;
  newScf[4] = 10;

  const FIXP_DBL diff =
      FDKaacEnc_countScfBitsDiff(oldScf, newScf, 5, 1, 4);

  EXPECT_NE(diff, (FIXP_DBL)0);
}

TEST(FDKaacEncSpecPeDiffTest, SkipsInactiveBandsAndInitializesConstPart) {
  PSY_OUT_CHANNEL psyOut = {};
  QC_OUT_CHANNEL qcOut = {};
  INT oldScf[MAX_GROUPED_SFB] = {};
  INT newScf[MAX_GROUPED_SFB] = {};
  FIXP_DBL constPe[MAX_GROUPED_SFB] = {};
  FIXP_DBL formFactor[MAX_GROUPED_SFB] = {};
  FIXP_DBL relevantLines[MAX_GROUPED_SFB] = {};
  for (int i = 0; i < MAX_GROUPED_SFB; ++i) {
    oldScf[i] = FDK_INT_MIN;
    newScf[i] = FDK_INT_MIN;
    constPe[i] = (FIXP_DBL)FDK_INT_MIN;
  }
  oldScf[0] = 2;
  oldScf[1] = 18;
  newScf[0] = 10;
  newScf[1] = 0;
  psyOut.sfbEnergyLdData = qcOut.sfbEnergyLdData;
  qcOut.sfbEnergyLdData[0] = FL2FXCONST_DBL(0.5f);
  qcOut.sfbEnergyLdData[1] = FL2FXCONST_DBL(0.25f);
  formFactor[0] = FL2FXCONST_DBL(-0.25f);
  formFactor[1] = FL2FXCONST_DBL(0.25f);
  relevantLines[0] = FL2FXCONST_DBL(0.5f);
  relevantLines[1] = FL2FXCONST_DBL(0.5f);

  const FIXP_DBL diff = FDKaacEnc_calcSpecPeDiff(
      &psyOut, &qcOut, oldScf, newScf, constPe, formFactor, relevantLines, 0,
      3);

  EXPECT_NE(diff, (FIXP_DBL)0);
  EXPECT_NE(constPe[0], (FIXP_DBL)FDK_INT_MIN);
  EXPECT_NE(constPe[1], (FIXP_DBL)FDK_INT_MIN);
  EXPECT_EQ(constPe[2], (FIXP_DBL)FDK_INT_MIN);
}

TEST(FDKaacEncImproveScfTest, KeepsScalefactorWhenDistortionIsAllowed) {
  FIXP_DBL spectrum[4] = {FL2FXCONST_DBL(0.125f), FL2FXCONST_DBL(0.125f),
                          FL2FXCONST_DBL(0.125f), FL2FXCONST_DBL(0.125f)};
  SHORT quantSpec[4] = {};
  SHORT quantSpecTmp[4] = {};
  FIXP_DBL dist = FL2FXCONST_DBL(-1.0f);
  INT minScfCalculated = -1;

  const INT scf = FDKaacEnc_improveScf(spectrum, quantSpec, quantSpecTmp, 4,
                                       FL2FXCONST_DBL(0.5f), 10, 0, &dist,
                                       &minScfCalculated, 0);

  EXPECT_GE(scf, 10);
  EXPECT_GE(minScfCalculated, 10);
  EXPECT_NE(dist, FL2FXCONST_DBL(-1.0f));
}

TEST(FDKaacEncEstimateScaleFactorsTest,
     CalculatesScalefactorForActiveBandAndClearsInactiveBand) {
  QC_OUT_CHANNEL qcOut = {};
  PSY_OUT_CHANNEL psyOut = {};
  QC_OUT_CHANNEL *qcChannels[2] = {&qcOut, nullptr};
  PSY_OUT_CHANNEL *psyChannels[2] = {&psyOut, nullptr};
  ConfigureContiguousBands(&psyOut, 2, 2, 4);
  psyOut.mdctSpectrum = qcOut.mdctSpectrum;
  psyOut.sfbEnergyLdData = qcOut.sfbEnergyLdData;
  for (int line = 0; line < 4; ++line) {
    qcOut.mdctSpectrum[line] = FL2FXCONST_DBL(0.25f);
  }
  for (int line = 4; line < 8; ++line) {
    qcOut.mdctSpectrum[line] = FL2FXCONST_DBL(0.125f);
  }
  qcOut.sfbEnergyLdData[0] = FL2FXCONST_DBL(0.5f);
  qcOut.sfbThresholdLdData[0] = FL2FXCONST_DBL(0.25f);
  qcOut.sfbEnergyLdData[1] = FL2FXCONST_DBL(0.125f);
  qcOut.sfbThresholdLdData[1] = FL2FXCONST_DBL(0.25f);
  FDKaacEnc_CalcFormFactor(qcChannels, psyChannels, 1);

  FDKaacEnc_EstimateScaleFactors(psyChannels, qcChannels, 0, 0, 1);

  EXPECT_NE(qcOut.globalGain, 0);
  EXPECT_GE(qcOut.scf[0], 0);
  EXPECT_EQ(qcOut.scf[1], 0);
  for (int line = 4; line < 8; ++line) {
    EXPECT_EQ(qcOut.mdctSpectrum[line], (FIXP_DBL)0);
  }
}
