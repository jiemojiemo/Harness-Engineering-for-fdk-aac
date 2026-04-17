#include <array>

#include <gtest/gtest.h>

#define mapSineFlagsPvc mapSineFlagsPvc_for_test
#define aliasingReduction aliasingReduction_for_test
#define calculateSbrEnvelope calculateSbrEnvelope_for_test
#define createSbrEnvelopeCalc createSbrEnvelopeCalc_for_test
#define deleteSbrEnvelopeCalc deleteSbrEnvelopeCalc_for_test
#define resetSbrEnvelopeCalc resetSbrEnvelopeCalc_for_test
#define rescaleSubbandSamples rescaleSubbandSamples_for_test
#define maxSubbandSample maxSubbandSample_for_test
#define ResetLimiterBands ResetLimiterBands_for_test
#include "../../libSBRdec/src/env_calc.cpp"
#undef mapSineFlagsPvc
#undef aliasingReduction
#undef calculateSbrEnvelope
#undef createSbrEnvelopeCalc
#undef deleteSbrEnvelopeCalc
#undef resetSbrEnvelopeCalc
#undef rescaleSubbandSamples
#undef maxSubbandSample
#undef ResetLimiterBands

namespace {

SBR_HEADER_DATA MakeHeaderData() {
  SBR_HEADER_DATA headerData = {};
  headerData.numberOfAnalysisBands = 32;
  headerData.sbrProcSmplRate = 32000;
  headerData.bs_data.freqScale = 1;
  headerData.bs_data.alterScale = 0;
  headerData.bs_data.startFreq = 5;
  headerData.bs_data.stopFreq = 10;
  headerData.bs_data.noise_bands = 2;
  headerData.bs_info.xover_band = 0;
  headerData.freqBandData.freqBandTable[0] = headerData.freqBandData.freqBandTableLo;
  headerData.freqBandData.freqBandTable[1] = headerData.freqBandData.freqBandTableHi;
  return headerData;
}

TEST(EnvCalcMapSineFlagsTest, MapsNewAndContinuingSinesToQmfBands) {
  UCHAR freqBandTable[] = {10, 14, 18};
  ULONG addHarmonics[ADD_HARMONICS_FLAGS_SIZE] = {0xC0000000UL, 0};
  ULONG harmFlagsPrev[ADD_HARMONICS_FLAGS_SIZE] = {1UL << 16, 0};
  ULONG harmFlagsPrevActive[ADD_HARMONICS_FLAGS_SIZE] = {0xFFFFFFFFUL,
                                                         0xFFFFFFFFUL};
  std::array<SCHAR, MAX_FREQ_COEFFS> sineMapped = {};

  mapSineFlags(freqBandTable, 2, addHarmonics, harmFlagsPrev,
               harmFlagsPrevActive, 5, sineMapped.data());

  EXPECT_EQ(sineMapped[2], 5);
  EXPECT_EQ(sineMapped[6], 0);
  EXPECT_EQ(sineMapped[0], 32);
  EXPECT_EQ(harmFlagsPrev[0], (1UL << 12) | (1UL << 16));
  EXPECT_EQ(harmFlagsPrevActive[0], (1UL << 12) | (1UL << 16));
  EXPECT_EQ(harmFlagsPrevActive[1], 0u);
}

TEST(EnvCalcMapSineFlagsTest, LeavesPreviousActiveFlagsClearWhenTransientStartsLater) {
  UCHAR freqBandTable[] = {4, 8};
  ULONG addHarmonics[ADD_HARMONICS_FLAGS_SIZE] = {0x80000000UL, 0};
  ULONG harmFlagsPrev[ADD_HARMONICS_FLAGS_SIZE] = {0, 0};
  ULONG harmFlagsPrevActive[ADD_HARMONICS_FLAGS_SIZE] = {0xFFFFFFFFUL,
                                                         0xFFFFFFFFUL};
  std::array<SCHAR, MAX_FREQ_COEFFS> sineMapped = {};

  mapSineFlags(freqBandTable, 1, addHarmonics, harmFlagsPrev,
               harmFlagsPrevActive, PVC_NTIMESLOT, sineMapped.data());

  EXPECT_EQ(sineMapped[2], PVC_NTIMESLOT);
  EXPECT_EQ(harmFlagsPrev[0], (1UL << 6));
  EXPECT_EQ(harmFlagsPrevActive[0], 0u);
  EXPECT_EQ(harmFlagsPrevActive[1], 0u);
}

TEST(EnvCalcMapSineFlagsPvcTest, RestoresPreviousActiveSinesWhenSbrFrameTrails) {
  UCHAR freqBandTable[] = {10, 14, 18};
  ULONG harmFlagsPrev[ADD_HARMONICS_FLAGS_SIZE] = {(1UL << 12) | (1UL << 16), 0};
  ULONG harmFlagsPrevActive[ADD_HARMONICS_FLAGS_SIZE] = {1UL << 12, 0};
  std::array<SCHAR, MAX_FREQ_COEFFS> sineMapped = {};
  SCHAR sinusoidalPosPrev = PVC_NTIMESLOT + 3;

  mapSineFlagsPvc_for_test(freqBandTable, 2, harmFlagsPrev,
                           harmFlagsPrevActive, sineMapped.data(), 7,
                           &sinusoidalPosPrev, 1);

  EXPECT_EQ(sineMapped[2], 0);
  EXPECT_EQ(sineMapped[6], 3);
  EXPECT_EQ(sinusoidalPosPrev, 7);
}

TEST(EnvCalcMapSineFlagsPvcTest, ClearsMappingWhenFrameIsNotTrailing) {
  UCHAR freqBandTable[] = {10, 14, 18};
  ULONG harmFlagsPrev[ADD_HARMONICS_FLAGS_SIZE] = {(1UL << 12) | (1UL << 16), 0};
  ULONG harmFlagsPrevActive[ADD_HARMONICS_FLAGS_SIZE] = {1UL << 12, 0};
  std::array<SCHAR, MAX_FREQ_COEFFS> sineMapped = {};
  SCHAR sinusoidalPosPrev = 2;

  mapSineFlagsPvc_for_test(freqBandTable, 2, harmFlagsPrev,
                           harmFlagsPrevActive, sineMapped.data(), 9,
                           &sinusoidalPosPrev, 0);

  EXPECT_EQ(sineMapped[2], 32);
  EXPECT_EQ(sineMapped[6], 32);
  EXPECT_EQ(sinusoidalPosPrev, 9);
}

TEST(EnvCalcLifecycleTest, CreateForFirstChannelClearsStateAndInitializesTables) {
  SBR_CALCULATE_ENVELOPE calcEnv = {};
  SBR_HEADER_DATA headerData = MakeHeaderData();

  calcEnv.phaseIndex = 9;
  calcEnv.filtBufferNoise_e = 5;
  calcEnv.startUp = 0;
  calcEnv.prevTranEnv = 7;
  calcEnv.harmIndex = 3;
  calcEnv.prevNNfb = 4;
  calcEnv.sinusoidal_positionPrev = 12;
  calcEnv.harmFlagsPrev[0] = 0xFFFFFFFFu;
  calcEnv.harmFlagsPrevActive[0] = 0xFFFFFFFFu;
  calcEnv.prevSbrNoiseFloorLevel[0] = FL2FXCONST_SGL(0.5f);
  calcEnv.prevFreqBandTableNoise[0] = 9;

  const SBR_ERROR err =
      createSbrEnvelopeCalc_for_test(&calcEnv, &headerData, 0, 0);

  ASSERT_EQ(err, SBRDEC_OK);
  EXPECT_EQ(calcEnv.phaseIndex, 0);
  EXPECT_EQ(calcEnv.filtBufferNoise_e, 0);
  EXPECT_EQ(calcEnv.startUp, 1);
  EXPECT_EQ(calcEnv.prevTranEnv, -1);
  EXPECT_EQ(calcEnv.harmIndex, 0);
  EXPECT_EQ(calcEnv.prevNNfb, 0);
  EXPECT_EQ(calcEnv.sinusoidal_positionPrev, 0);
  EXPECT_EQ(calcEnv.harmFlagsPrev[0], 0u);
  EXPECT_EQ(calcEnv.harmFlagsPrevActive[0], 0u);
  EXPECT_EQ(calcEnv.prevSbrNoiseFloorLevel[0], FIXP_SGL(0));
  EXPECT_EQ(calcEnv.prevFreqBandTableNoise[0], 0);
  EXPECT_GT(headerData.freqBandData.nSfb[0], 0);
  EXPECT_GT(headerData.freqBandData.nSfb[1], 0);
}

TEST(EnvCalcLifecycleTest, CreateForLaterChannelSkipsFrequencyTableReset) {
  SBR_CALCULATE_ENVELOPE calcEnv = {};
  SBR_HEADER_DATA headerData = {};

  calcEnv.phaseIndex = 6;
  calcEnv.filtBufferNoise_e = -4;
  calcEnv.startUp = 0;
  calcEnv.harmFlagsPrev[0] = 3u;

  const SBR_ERROR err =
      createSbrEnvelopeCalc_for_test(&calcEnv, &headerData, 1, 0);

  ASSERT_EQ(err, SBRDEC_OK);
  EXPECT_EQ(calcEnv.phaseIndex, 0);
  EXPECT_EQ(calcEnv.filtBufferNoise_e, 0);
  EXPECT_EQ(calcEnv.startUp, 1);
  EXPECT_EQ(calcEnv.harmFlagsPrev[0], 0u);
  EXPECT_EQ(headerData.freqBandData.nSfb[0], 0);
  EXPECT_EQ(headerData.freqBandData.nSfb[1], 0);
}

TEST(EnvCalcLifecycleTest, ResetAndDeleteExposeStablePublicBehavior) {
  SBR_CALCULATE_ENVELOPE calcEnv = {};

  calcEnv.phaseIndex = 4;
  calcEnv.filtBufferNoise_e = 3;
  calcEnv.startUp = 0;

  resetSbrEnvelopeCalc_for_test(&calcEnv);

  EXPECT_EQ(calcEnv.phaseIndex, 0);
  EXPECT_EQ(calcEnv.filtBufferNoise_e, 0);
  EXPECT_EQ(calcEnv.startUp, 1);
  EXPECT_EQ(deleteSbrEnvelopeCalc_for_test(&calcEnv), 0);
}

TEST(EnvCalcEqualizeFiltBufferExpTest, AlignsExponentsAcrossAllBranches) {
  std::array<FIXP_DBL, 3> filtBuffer = {FL2FXCONST_DBL(0.5f),
                                        FL2FXCONST_DBL(0.125f),
                                        FL2FXCONST_DBL(0.75f)};
  std::array<SCHAR, 3> filtBufferE = {1, 3, 5};
  std::array<FIXP_DBL, 3> nrgGain = {FL2FXCONST_DBL(0.25f),
                                     FL2FXCONST_DBL(0.25f),
                                     FL2FXCONST_DBL(0.5f)};
  std::array<SCHAR, 3> nrgGainE = {3, 2, 1};

  equalizeFiltBufferExp(filtBuffer.data(), filtBufferE.data(), nrgGain.data(),
                        nrgGainE.data(), static_cast<int>(filtBuffer.size()));

  EXPECT_EQ(filtBufferE[0], 3);
  EXPECT_EQ(filtBuffer[0], FL2FXCONST_DBL(0.125f));
  EXPECT_EQ(filtBufferE[1], 2);
  EXPECT_EQ(filtBuffer[1], FL2FXCONST_DBL(0.25f));
  EXPECT_EQ(filtBufferE[2], 5);
  EXPECT_EQ(nrgGainE[2], 5);
  EXPECT_LT(nrgGain[2], FL2FXCONST_DBL(0.5f));
}

TEST(EnvCalcRescaleSubbandSamplesTest, ScalesRealAndImaginaryBandsWithinSelectedWindow) {
  std::array<std::array<FIXP_DBL, 4>, 2> real = {{
      {FL2FXCONST_DBL(0.125f), FL2FXCONST_DBL(0.125f), FL2FXCONST_DBL(0.125f), FL2FXCONST_DBL(0.125f)},
      {FL2FXCONST_DBL(0.25f), FL2FXCONST_DBL(0.25f), FL2FXCONST_DBL(0.25f), FL2FXCONST_DBL(0.25f)},
  }};
  std::array<std::array<FIXP_DBL, 4>, 2> imag = {{
      {FL2FXCONST_DBL(0.0625f), FL2FXCONST_DBL(0.0625f), FL2FXCONST_DBL(0.0625f), FL2FXCONST_DBL(0.0625f)},
      {FL2FXCONST_DBL(0.125f), FL2FXCONST_DBL(0.125f), FL2FXCONST_DBL(0.125f), FL2FXCONST_DBL(0.125f)},
  }};
  std::array<FIXP_DBL*, 2> realPtrs = {real[0].data(), real[1].data()};
  std::array<FIXP_DBL*, 2> imagPtrs = {imag[0].data(), imag[1].data()};

  rescaleSubbandSamples_for_test(realPtrs.data(), imagPtrs.data(), 1, 3, 0, 2,
                                 1);

  EXPECT_EQ(real[0][0], FL2FXCONST_DBL(0.125f));
  EXPECT_EQ(real[0][1], FL2FXCONST_DBL(0.25f));
  EXPECT_EQ(real[0][2], FL2FXCONST_DBL(0.25f));
  EXPECT_EQ(real[0][3], FL2FXCONST_DBL(0.125f));
  EXPECT_EQ(imag[1][1], FL2FXCONST_DBL(0.25f));
  EXPECT_EQ(imag[1][2], FL2FXCONST_DBL(0.25f));
}

TEST(EnvCalcRescaleSubbandSamplesTest, HandlesRealOnlyAndNoOpInputs) {
  std::array<std::array<FIXP_DBL, 3>, 2> real = {{
      {FL2FXCONST_DBL(0.125f), FL2FXCONST_DBL(0.25f), FL2FXCONST_DBL(0.125f)},
      {FL2FXCONST_DBL(0.0625f), FL2FXCONST_DBL(0.125f), FL2FXCONST_DBL(0.0625f)},
  }};
  std::array<FIXP_DBL*, 2> realPtrs = {real[0].data(), real[1].data()};

  rescaleSubbandSamples_for_test(realPtrs.data(), nullptr, 0, 2, 0, 2, -1);

  EXPECT_EQ(real[0][0], FL2FXCONST_DBL(0.0625f));
  EXPECT_EQ(real[0][1], FL2FXCONST_DBL(0.125f));
  EXPECT_EQ(real[1][1], FL2FXCONST_DBL(0.0625f));

  const auto snapshot = real;
  rescaleSubbandSamples_for_test(realPtrs.data(), nullptr, 1, 1, 0, 2, 3);
  EXPECT_EQ(real, snapshot);

  rescaleSubbandSamples_for_test(realPtrs.data(), nullptr, 0, 2, 0, 2, 0);
  EXPECT_EQ(real, snapshot);
}

TEST(EnvCalcMaxSubbandSampleTest, ReturnsZeroForEmptyRangeAndAdjustsPowerOfTwoInput) {
  std::array<std::array<FIXP_DBL, 3>, 1> real = {{
      {FL2FXCONST_DBL(0.25f), FL2FXCONST_DBL(0.0f), FL2FXCONST_DBL(0.0f)},
  }};
  std::array<FIXP_DBL*, 1> realPtrs = {real[0].data()};

  EXPECT_EQ(maxSubbandSample_for_test(realPtrs.data(), nullptr, 1, 1, 0, 1), 0);

  const FIXP_DBL maxVal =
      maxSubbandSample_for_test(realPtrs.data(), nullptr, 0, 1, 0, 1);
  EXPECT_GT(maxVal, FL2FXCONST_DBL(0.25f));
}

TEST(EnvCalcMaxSubbandSampleTest, ConsidersImaginarySamplesWhenPresent) {
  std::array<std::array<FIXP_DBL, 2>, 2> real = {{
      {FL2FXCONST_DBL(0.125f), FL2FXCONST_DBL(0.0f)},
      {FL2FXCONST_DBL(0.0f), FL2FXCONST_DBL(0.0f)},
  }};
  std::array<std::array<FIXP_DBL, 2>, 2> imag = {{
      {FL2FXCONST_DBL(0.0f), FL2FXCONST_DBL(-0.5f)},
      {FL2FXCONST_DBL(0.25f), FL2FXCONST_DBL(0.0f)},
  }};
  std::array<FIXP_DBL*, 2> realPtrs = {real[0].data(), real[1].data()};
  std::array<FIXP_DBL*, 2> imagPtrs = {imag[0].data(), imag[1].data()};

  const FIXP_DBL realOnly =
      maxSubbandSample_for_test(realPtrs.data(), nullptr, 0, 2, 0, 2);
  const FIXP_DBL complexMax =
      maxSubbandSample_for_test(realPtrs.data(), imagPtrs.data(), 0, 2, 0, 2);

  EXPECT_GT(realOnly, FIXP_DBL(0));
  EXPECT_GT(complexMax, realOnly);
}

TEST(EnvCalcAliasingReductionTest, LeavesGainsUntouchedWhenNoGroupsAreFormed) {
  ENV_CALC_NRGS nrgs = {};
  std::array<FIXP_DBL, 3> degreeAlias = {FL2FXCONST_DBL(0.0f),
                                         FL2FXCONST_DBL(0.0f),
                                         FL2FXCONST_DBL(0.0f)};
  std::array<UCHAR, 3> useAliasReduction = {0, 0, 0};

  nrgs.nrgGain[0] = FL2FXCONST_DBL(0.5f);
  nrgs.nrgGain[1] = FL2FXCONST_DBL(0.25f);
  nrgs.nrgGain[2] = FL2FXCONST_DBL(0.125f);

  const auto before = nrgs;
  aliasingReduction_for_test(degreeAlias.data(), &nrgs,
                             useAliasReduction.data(), 3);

  EXPECT_EQ(nrgs.nrgGain[0], before.nrgGain[0]);
  EXPECT_EQ(nrgs.nrgGain[1], before.nrgGain[1]);
  EXPECT_EQ(nrgs.nrgGain[2], before.nrgGain[2]);
}

TEST(EnvCalcAliasingReductionTest, ModifiesGroupedBandsWhenAliasingIsEnabled) {
  ENV_CALC_NRGS nrgs = {};
  std::array<FIXP_DBL, 2> degreeAlias = {FL2FXCONST_DBL(0.25f),
                                         FL2FXCONST_DBL(0.5f)};
  std::array<UCHAR, 2> useAliasReduction = {1, 0};

  nrgs.nrgGain[0] = FL2FXCONST_DBL(0.75f);
  nrgs.nrgGain[1] = FL2FXCONST_DBL(0.25f);
  nrgs.nrgEst[0] = FL2FXCONST_DBL(0.25f);
  nrgs.nrgEst[1] = FL2FXCONST_DBL(0.125f);

  aliasingReduction_for_test(degreeAlias.data(), &nrgs,
                             useAliasReduction.data(), 2);

  EXPECT_NE(nrgs.nrgGain[0], FL2FXCONST_DBL(0.75f));
  EXPECT_NE(nrgs.nrgGain[1], FL2FXCONST_DBL(0.25f));
}

TEST(EnvCalcResetLimiterBandsTest, UsesSingleLimiterBandForDensityZero) {
  UCHAR limiterBandTable[MAX_FREQ_COEFFS / 2 + MAX_NUM_PATCHES + 1] = {};
  UCHAR noLimiterBands = 0;
  UCHAR freqBandTable[] = {10, 14, 18};
  PATCH_PARAM patchParam[MAX_NUM_PATCHES] = {};
  int xOverQmf[MAX_NUM_PATCHES] = {};

  const SBR_ERROR err =
      ResetLimiterBands_for_test(limiterBandTable, &noLimiterBands, freqBandTable,
                                 2, patchParam, 0, 0, 1, xOverQmf, 0);

  ASSERT_EQ(err, SBRDEC_OK);
  EXPECT_EQ(noLimiterBands, 1);
  EXPECT_EQ(limiterBandTable[0], 0);
  EXPECT_EQ(limiterBandTable[1], 8);
}

TEST(EnvCalcResetLimiterBandsTest, SupportsXOverAndPatchBasedLimiterConstruction) {
  UCHAR limiterBandTable[MAX_FREQ_COEFFS / 2 + MAX_NUM_PATCHES + 1] = {};
  UCHAR noLimiterBands = 0;
  UCHAR freqBandTable[] = {10, 14, 18, 22};
  PATCH_PARAM patchParam[MAX_NUM_PATCHES] = {};
  int xOverQmf[MAX_NUM_PATCHES] = {};

  xOverQmf[1] = 16;
  xOverQmf[2] = 20;

  SBR_ERROR err = ResetLimiterBands_for_test(
      limiterBandTable, &noLimiterBands, freqBandTable, 3, patchParam, 0, 1, 0,
      xOverQmf, 1);

  ASSERT_EQ(err, SBRDEC_OK);
  EXPECT_GE(noLimiterBands, 1);
  EXPECT_EQ(limiterBandTable[0], 0);
  EXPECT_EQ(limiterBandTable[noLimiterBands], 12);

  patchParam[0].guardStartBand = 15;
  patchParam[1].guardStartBand = 19;
  err = ResetLimiterBands_for_test(limiterBandTable, &noLimiterBands,
                                   freqBandTable, 3, patchParam, 2, 2, 1,
                                   nullptr, 0);

  ASSERT_EQ(err, SBRDEC_OK);
  EXPECT_GE(noLimiterBands, 1);
  EXPECT_EQ(limiterBandTable[0], 0);
  EXPECT_EQ(limiterBandTable[noLimiterBands], 12);
}

}  // namespace
