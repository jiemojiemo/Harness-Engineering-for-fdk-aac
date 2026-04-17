#include <gtest/gtest.h>

#include "sf_estim.h"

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
