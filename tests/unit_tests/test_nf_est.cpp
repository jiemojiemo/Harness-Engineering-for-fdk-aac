#include <array>

#include <gtest/gtest.h>

#define FDKsbrEnc_sbrNoiseFloorEstimateQmf \
  FDKsbrEnc_sbrNoiseFloorEstimateQmf_for_test
#define FDKsbrEnc_InitSbrNoiseFloorEstimate \
  FDKsbrEnc_InitSbrNoiseFloorEstimate_for_test
#define FDKsbrEnc_resetSbrNoiseFloorEstimate \
  FDKsbrEnc_resetSbrNoiseFloorEstimate_for_test
#define FDKsbrEnc_deleteSbrNoiseFloorEstimate \
  FDKsbrEnc_deleteSbrNoiseFloorEstimate_for_test
#include "../../libSBRenc/src/nf_est.cpp"
#undef FDKsbrEnc_sbrNoiseFloorEstimateQmf
#undef FDKsbrEnc_InitSbrNoiseFloorEstimate
#undef FDKsbrEnc_resetSbrNoiseFloorEstimate
#undef FDKsbrEnc_deleteSbrNoiseFloorEstimate

namespace {

using QuotaRow = std::array<FIXP_DBL, 4>;
using QuotaStorage = std::array<QuotaRow, 2>;

std::array<FIXP_DBL*, 2> MakeQuotaMatrix(QuotaStorage& storage) {
  return {storage[0].data(), storage[1].data()};
}

TEST(NfEstDownSampleLoResTest, DownsamplesReferenceBandsEvenly) {
  const UCHAR freqBandTableRef[] = {0, 2, 4, 6, 8};
  INT result[3] = {};

  ASSERT_EQ(downSampleLoRes(result, 2, freqBandTableRef, 4), 0);
  EXPECT_EQ(result[0], 0);
  EXPECT_EQ(result[1], 4);
  EXPECT_EQ(result[2], 8);
}

TEST(NfEstDownSampleLoResTest, ReturnsErrorWhenNoReferenceBandsAreAvailable) {
  const UCHAR freqBandTableRef[] = {7};
  INT result[2] = {};

  EXPECT_EQ(downSampleLoRes(result, 1, freqBandTableRef, 0), 1);
}

TEST(NfEstSmoothingTest, ReplicatesCurrentEnvelopeAcrossHistoryForTransientFrames) {
  FIXP_DBL noiseLevels[] = {FL2FXCONST_DBL(0.20f), FL2FXCONST_DBL(0.35f)};
  FIXP_DBL prevNoiseLevels[NF_SMOOTHING_LENGTH][MAX_NUM_NOISE_VALUES] = {};

  smoothingOfNoiseLevels(noiseLevels, 1, 2, prevNoiseLevels, smoothFilter, 1);

  for (int i = 0; i < NF_SMOOTHING_LENGTH; ++i) {
    EXPECT_EQ(prevNoiseLevels[i][0], FL2FXCONST_DBL(0.20f));
    EXPECT_EQ(prevNoiseLevels[i][1], FL2FXCONST_DBL(0.35f));
  }
}

TEST(NfEstSmoothingTest, ShiftsNoiseHistoryWhenTransientFlagIsCleared) {
  FIXP_DBL noiseLevels[] = {FL2FXCONST_DBL(0.50f)};
  FIXP_DBL prevNoiseLevels[NF_SMOOTHING_LENGTH][MAX_NUM_NOISE_VALUES] = {};
  prevNoiseLevels[0][0] = FL2FXCONST_DBL(0.10f);
  prevNoiseLevels[1][0] = FL2FXCONST_DBL(0.20f);
  prevNoiseLevels[2][0] = FL2FXCONST_DBL(0.30f);
  prevNoiseLevels[3][0] = FL2FXCONST_DBL(0.40f);

  smoothingOfNoiseLevels(noiseLevels, 1, 1, prevNoiseLevels, smoothFilter, 0);

  EXPECT_EQ(prevNoiseLevels[0][0], FL2FXCONST_DBL(0.20f));
  EXPECT_EQ(prevNoiseLevels[1][0], FL2FXCONST_DBL(0.30f));
  EXPECT_EQ(prevNoiseLevels[2][0], FL2FXCONST_DBL(0.40f));
  EXPECT_EQ(prevNoiseLevels[3][0], FL2FXCONST_DBL(0.50f));
  EXPECT_NE(noiseLevels[0], FL2FXCONST_DBL(0.50f));
}

TEST(NfEstQmfBasedNoiseFloorDetectionTest, RaisesSilentInputAboveZero) {
  QuotaStorage quotaStorage = {};
  auto quotaMatrix = MakeQuotaMatrix(quotaStorage);
  const SCHAR indexVector[] = {0, 1, 2, 3};
  FIXP_DBL noiseLevel = FL2FXCONST_DBL(0.0f);

  qmfBasedNoiseFloorDetection(&noiseLevel, quotaMatrix.data(),
                              const_cast<SCHAR*>(indexVector), 0, 2, 1, 3,
                              (FIXP_DBL)MAXVAL_DBL,
                              ((FIXP_DBL)MAXVAL_DBL) >>
                                  NOISE_FLOOR_OFFSET_SCALING,
                              0, FL2FXCONST_DBL(0.25f), INVF_OFF,
                              INVF_HIGH_LEVEL);

  EXPECT_GT(noiseLevel, FL2FXCONST_DBL(0.0f));
}

TEST(NfEstQmfBasedNoiseFloorDetectionTest, SkipsOffsetScalingWhenMissingHarmonicsArePresent) {
  QuotaStorage quotaStorage = {
      QuotaRow{FL2FXCONST_DBL(0.05f), FL2FXCONST_DBL(0.10f),
               FL2FXCONST_DBL(0.40f), FL2FXCONST_DBL(0.05f)},
      QuotaRow{FL2FXCONST_DBL(0.05f), FL2FXCONST_DBL(0.10f),
               FL2FXCONST_DBL(0.40f), FL2FXCONST_DBL(0.05f)}};
  auto quotaMatrix = MakeQuotaMatrix(quotaStorage);
  SCHAR indexVector[] = {0, 2, 2, 3};
  FIXP_DBL regularNoiseLevel = FL2FXCONST_DBL(0.0f);
  FIXP_DBL missingHarmonicNoiseLevel = FL2FXCONST_DBL(0.0f);
  const FIXP_DBL halfOffset =
      ((FIXP_DBL)MAXVAL_DBL) >> (NOISE_FLOOR_OFFSET_SCALING + 1);

  qmfBasedNoiseFloorDetection(&regularNoiseLevel, quotaMatrix.data(), indexVector,
                              0, 2, 1, 3, (FIXP_DBL)MAXVAL_DBL, halfOffset, 0,
                              FL2FXCONST_DBL(0.25f), INVF_OFF, INVF_HIGH_LEVEL);
  qmfBasedNoiseFloorDetection(&missingHarmonicNoiseLevel, quotaMatrix.data(),
                              indexVector, 0, 2, 1, 3, (FIXP_DBL)MAXVAL_DBL,
                              halfOffset, 1, FL2FXCONST_DBL(0.25f), INVF_OFF,
                              INVF_HIGH_LEVEL);

  EXPECT_LT(regularNoiseLevel, missingHarmonicNoiseLevel);
}

TEST(NfEstQmfBasedNoiseFloorDetectionTest, UsesComputedDifferenceForHighInverseFiltering) {
  QuotaStorage quotaStorage = {
      QuotaRow{FL2FXCONST_DBL(0.01f), FL2FXCONST_DBL(0.01f),
               FL2FXCONST_DBL(0.02f), FL2FXCONST_DBL(0.80f)},
      QuotaRow{FL2FXCONST_DBL(0.01f), FL2FXCONST_DBL(0.01f),
               FL2FXCONST_DBL(0.02f), FL2FXCONST_DBL(0.80f)}};
  auto quotaMatrix = MakeQuotaMatrix(quotaStorage);
  SCHAR indexVector[] = {0, 3, 2, 3};
  FIXP_DBL relaxedNoiseLevel = FL2FXCONST_DBL(0.0f);
  FIXP_DBL computedNoiseLevel = FL2FXCONST_DBL(0.0f);
  const FIXP_DBL neutralOffset =
      ((FIXP_DBL)MAXVAL_DBL) >> NOISE_FLOOR_OFFSET_SCALING;

  qmfBasedNoiseFloorDetection(&relaxedNoiseLevel, quotaMatrix.data(), indexVector,
                              0, 2, 1, 2, (FIXP_DBL)MAXVAL_DBL, neutralOffset,
                              0, (FIXP_DBL)MAXVAL_DBL, INVF_LOW_LEVEL,
                              INVF_OFF);
  qmfBasedNoiseFloorDetection(&computedNoiseLevel, quotaMatrix.data(), indexVector,
                              0, 2, 1, 2, (FIXP_DBL)MAXVAL_DBL, neutralOffset,
                              0, (FIXP_DBL)MAXVAL_DBL, INVF_LOW_LEVEL,
                              INVF_HIGH_LEVEL);

  EXPECT_GT(computedNoiseLevel, relaxedNoiseLevel);
}

TEST(NfEstInitTest, ConfiguresSpeechDefaultsAndUnityOffset) {
  SBR_NOISE_FLOOR_ESTIMATE estimate = {};
  const UCHAR freqBandTable[] = {1, 3};

  ASSERT_EQ(FDKsbrEnc_InitSbrNoiseFloorEstimate_for_test(
                &estimate, 6, freqBandTable, 1, 0, 0, 16, 1u),
            0);

  EXPECT_EQ(estimate.smoothFilter, smoothFilter);
  EXPECT_EQ(estimate.weightFac, (FIXP_DBL)MAXVAL_DBL);
  EXPECT_EQ(estimate.diffThres, INVF_LOW_LEVEL);
  EXPECT_EQ(estimate.ana_max_level, (FIXP_DBL)MAXVAL_DBL);
  EXPECT_EQ(estimate.noNoiseBands, 1);
  EXPECT_EQ(estimate.freqBandTableQmf[0], 1);
  EXPECT_EQ(estimate.freqBandTableQmf[1], 3);
  EXPECT_EQ(estimate.noiseFloorOffset[0],
            ((FIXP_DBL)MAXVAL_DBL) >> NOISE_FLOOR_OFFSET_SCALING);
}

TEST(NfEstInitTest, ConfiguresMusicDefaultsAndScaledOffset) {
  SBR_NOISE_FLOOR_ESTIMATE estimate = {};
  const UCHAR freqBandTable[] = {1, 3};

  ASSERT_EQ(FDKsbrEnc_InitSbrNoiseFloorEstimate_for_test(
                &estimate, 3, freqBandTable, 1, 0, 6, 16, 0u),
            0);

  EXPECT_EQ(estimate.weightFac, FL2FXCONST_DBL(0.25f));
  EXPECT_EQ(estimate.diffThres, INVF_MID_LEVEL);
  EXPECT_EQ(estimate.ana_max_level, FL2FXCONST_DBL(0.5f));
  EXPECT_NE(estimate.noiseFloorOffset[0],
            ((FIXP_DBL)MAXVAL_DBL) >> NOISE_FLOOR_OFFSET_SCALING);
}

TEST(NfEstInitTest, MapsNegativeThreeDecibelLimitToOneEighth) {
  SBR_NOISE_FLOOR_ESTIMATE estimate = {};
  const UCHAR freqBandTable[] = {1, 3};

  ASSERT_EQ(FDKsbrEnc_InitSbrNoiseFloorEstimate_for_test(
                &estimate, -3, freqBandTable, 1, 0, 0, 16, 0u),
            0);

  EXPECT_EQ(estimate.ana_max_level, FL2FXCONST_DBL(0.125f));
}

TEST(NfEstInitTest, FallsBackToFullScaleForUnknownAnalysisMaxLevel) {
  SBR_NOISE_FLOOR_ESTIMATE estimate = {};
  const UCHAR freqBandTable[] = {1, 3};

  ASSERT_EQ(FDKsbrEnc_InitSbrNoiseFloorEstimate_for_test(
                &estimate, 1, freqBandTable, 1, 0, 0, 16, 0u),
            0);

  EXPECT_EQ(estimate.ana_max_level, (FIXP_DBL)MAXVAL_DBL);
}

TEST(NfEstInitTest, PropagatesResetFailures) {
  SBR_NOISE_FLOOR_ESTIMATE estimate = {};
  const UCHAR freqBandTable[] = {4};

  EXPECT_EQ(FDKsbrEnc_InitSbrNoiseFloorEstimate_for_test(&estimate, 6,
                                                         freqBandTable, 0, 0, 0,
                                                         16, 0u),
            1);
}

TEST(NfEstResetTest, UsesSingleNoiseBandWhenNoiseBandsAreDisabled) {
  SBR_NOISE_FLOOR_ESTIMATE estimate = {};
  const UCHAR freqBandTable[] = {5, 9, 13};
  estimate.noiseBands = 0;

  ASSERT_EQ(FDKsbrEnc_resetSbrNoiseFloorEstimate_for_test(&estimate, freqBandTable,
                                                          2),
            0);

  EXPECT_EQ(estimate.noNoiseBands, 1);
  EXPECT_EQ(estimate.freqBandTableQmf[0], 5);
  EXPECT_EQ(estimate.freqBandTableQmf[1], 13);
}

TEST(NfEstResetTest, ClampsComputedNoiseBandsToSupportedMaximum) {
  SBR_NOISE_FLOOR_ESTIMATE estimate = {};
  const UCHAR freqBandTable[] = {1, 2, 4, 8, 16, 32, 64};
  estimate.noiseBands = 10;

  ASSERT_EQ(FDKsbrEnc_resetSbrNoiseFloorEstimate_for_test(&estimate, freqBandTable,
                                                          6),
            0);

  EXPECT_EQ(estimate.noNoiseBands, MAX_NUM_NOISE_COEFFS);
  EXPECT_EQ(estimate.freqBandTableQmf[0], 1);
  EXPECT_EQ(estimate.freqBandTableQmf[MAX_NUM_NOISE_COEFFS], 64);
}

TEST(NfEstResetTest, RoundsVerySmallDerivedBandCountsUpToOne) {
  SBR_NOISE_FLOOR_ESTIMATE estimate = {};
  const UCHAR freqBandTable[] = {10, 11};
  estimate.noiseBands = 1;

  ASSERT_EQ(FDKsbrEnc_resetSbrNoiseFloorEstimate_for_test(&estimate, freqBandTable,
                                                          1),
            0);

  EXPECT_EQ(estimate.noNoiseBands, 1);
  EXPECT_EQ(estimate.freqBandTableQmf[0], 10);
  EXPECT_EQ(estimate.freqBandTableQmf[1], 11);
}

TEST(NfEstEstimateQmfTest, ProcessesSingleNoiseEnvelope) {
  SBR_NOISE_FLOOR_ESTIMATE estimate = {};
  SBR_FRAME_INFO frameInfo = {};
  QuotaStorage quotaStorage = {
      QuotaRow{FL2FXCONST_DBL(0.05f), FL2FXCONST_DBL(0.10f),
               FL2FXCONST_DBL(0.40f), FL2FXCONST_DBL(0.05f)},
      QuotaRow{FL2FXCONST_DBL(0.06f), FL2FXCONST_DBL(0.12f),
               FL2FXCONST_DBL(0.45f), FL2FXCONST_DBL(0.05f)}};
  auto quotaMatrix = MakeQuotaMatrix(quotaStorage);
  SCHAR indexVector[] = {0, 2, 2, 3};
  FIXP_DBL noiseLevels[MAX_NUM_NOISE_VALUES] = {};
  INVF_MODE invFiltLevels[] = {INVF_HIGH_LEVEL};

  ASSERT_EQ(FDKsbrEnc_InitSbrNoiseFloorEstimate_for_test(&estimate, 6,
                                                         reinterpret_cast<const UCHAR*>(
                                                             (const UCHAR[]){1, 3}),
                                                         1, 0, 0, 16, 0u),
            0);
  frameInfo.nNoiseEnvelopes = 1;

  FDKsbrEnc_sbrNoiseFloorEstimateQmf_for_test(
      &estimate, &frameInfo, noiseLevels, quotaMatrix.data(), indexVector, 0, 0,
      3, 1, invFiltLevels, 0);

  EXPECT_NE(noiseLevels[0], (FIXP_DBL)0);
  EXPECT_EQ(estimate.prevNoiseLevels[0][0], estimate.prevNoiseLevels[3][0]);
}

TEST(NfEstEstimateQmfTest, ProcessesTwoNoiseEnvelopesAcrossBands) {
  SBR_NOISE_FLOOR_ESTIMATE estimate = {};
  SBR_FRAME_INFO frameInfo = {};
  QuotaStorage quotaStorage = {
      QuotaRow{FL2FXCONST_DBL(0.05f), FL2FXCONST_DBL(0.10f),
               FL2FXCONST_DBL(0.20f), FL2FXCONST_DBL(0.40f)},
      QuotaRow{FL2FXCONST_DBL(0.05f), FL2FXCONST_DBL(0.30f),
               FL2FXCONST_DBL(0.15f), FL2FXCONST_DBL(0.50f)}};
  auto quotaMatrix = MakeQuotaMatrix(quotaStorage);
  SCHAR indexVector[] = {0, 2, 3, 3};
  FIXP_DBL noiseLevels[MAX_NUM_NOISE_VALUES] = {};
  INVF_MODE invFiltLevels[] = {INVF_OFF, INVF_HIGH_LEVEL};

  estimate.noNoiseBands = 2;
  estimate.freqBandTableQmf[0] = 1;
  estimate.freqBandTableQmf[1] = 2;
  estimate.freqBandTableQmf[2] = 4;
  estimate.smoothFilter = smoothFilter;
  estimate.weightFac = FL2FXCONST_DBL(0.25f);
  estimate.diffThres = INVF_LOW_LEVEL;
  estimate.ana_max_level = (FIXP_DBL)MAXVAL_DBL;
  estimate.noiseFloorOffset[0] =
      ((FIXP_DBL)MAXVAL_DBL) >> NOISE_FLOOR_OFFSET_SCALING;
  estimate.noiseFloorOffset[1] =
      ((FIXP_DBL)MAXVAL_DBL) >> NOISE_FLOOR_OFFSET_SCALING;
  estimate.prevNoiseLevels[0][0] = FL2FXCONST_DBL(0.10f);

  frameInfo.nNoiseEnvelopes = 2;

  FDKsbrEnc_sbrNoiseFloorEstimateQmf_for_test(
      &estimate, &frameInfo, noiseLevels, quotaMatrix.data(), indexVector, 0, 0,
      3, 0, invFiltLevels, 0);

  EXPECT_NE(noiseLevels[0], (FIXP_DBL)0);
  EXPECT_NE(noiseLevels[1], (FIXP_DBL)0);
  EXPECT_NE(noiseLevels[2], (FIXP_DBL)0);
  EXPECT_NE(noiseLevels[3], (FIXP_DBL)0);
  EXPECT_NE(noiseLevels[0], noiseLevels[2]);
  EXPECT_NE(estimate.prevNoiseLevels[0][0], FL2FXCONST_DBL(0.10f));
}

TEST(NfEstDeleteTest, AcceptsNullAndValidHandles) {
  SBR_NOISE_FLOOR_ESTIMATE estimate = {};

  FDKsbrEnc_deleteSbrNoiseFloorEstimate_for_test(nullptr);
  FDKsbrEnc_deleteSbrNoiseFloorEstimate_for_test(&estimate);

  SUCCEED();
}

}  // namespace
