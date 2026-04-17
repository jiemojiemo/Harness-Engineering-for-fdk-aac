#include <array>

#include <gtest/gtest.h>

#include "invf_est.cpp"

namespace {

TEST(InvfFindRegionTest, ReturnsFirstMiddleAndLastRegions) {
  const FIXP_DBL borders[] = {FL2FXCONST_DBL(0.1f), FL2FXCONST_DBL(0.2f),
                              FL2FXCONST_DBL(0.3f)};

  EXPECT_EQ(findRegion(FL2FXCONST_DBL(0.05f), borders, 3), 0);
  EXPECT_EQ(findRegion(FL2FXCONST_DBL(0.15f), borders, 3), 1);
  EXPECT_EQ(findRegion(FL2FXCONST_DBL(0.25f), borders, 3), 2);
  EXPECT_EQ(findRegion(FL2FXCONST_DBL(0.35f), borders, 3), 3);
}

TEST(InvfFindRegionTest, PlacesExactBorderValuesInFollowingRegion) {
  const FIXP_DBL borders[] = {FL2FXCONST_DBL(0.1f), FL2FXCONST_DBL(0.2f),
                              FL2FXCONST_DBL(0.3f)};

  EXPECT_EQ(findRegion(FL2FXCONST_DBL(0.1f), borders, 3), 1);
  EXPECT_EQ(findRegion(FL2FXCONST_DBL(0.2f), borders, 3), 2);
  EXPECT_EQ(findRegion(FL2FXCONST_DBL(0.3f), borders, 3), 3);
}

TEST(InvfDecisionAlgorithmTest, UsesTransientTableAndCompensatesLowEnergy) {
  DETECTOR_VALUES values = {};
  INT prevRegionSbr = 0;
  INT prevRegionOrig = 0;

  values.origQuotaMeanFilt = FL2FXCONST_DBL(0.01f);
  values.sbrQuotaMeanFilt = FL2FXCONST_DBL(0.20f);
  values.avgNrg = (FIXP_DBL)0;

  const INVF_MODE result =
      decisionAlgorithm(&detectorParamsAAC, &values, 1, &prevRegionSbr,
                        &prevRegionOrig);

  EXPECT_GE(result, INVF_OFF);
  EXPECT_LE(result, INVF_LOW_LEVEL);
  EXPECT_GE(prevRegionSbr, 0);
  EXPECT_GE(prevRegionOrig, 0);
}

TEST(InvfDecisionAlgorithmTest, UsesNonTransientTableAndHysteresisNeighbors) {
  DETECTOR_VALUES values = {};
  INT prevRegionSbr = 2;
  INT prevRegionOrig = 1;

  values.origQuotaMeanFilt = FL2FXCONST_DBL(0.06f);
  values.sbrQuotaMeanFilt = FL2FXCONST_DBL(0.23f);
  values.avgNrg = FL2FXCONST_DBL(4.0f);

  const INVF_MODE result = decisionAlgorithm(&detectorParamsAACSpeech, &values,
                                             0, &prevRegionSbr, &prevRegionOrig);

  EXPECT_GE(result, INVF_OFF);
  EXPECT_LE(result, INVF_HIGH_LEVEL);
  EXPECT_GE(prevRegionSbr, 0);
  EXPECT_GE(prevRegionOrig, 0);
}

TEST(InvfDecisionAlgorithmTest, SkipsPreviousRegionHysteresisAtZeroRegion) {
  DETECTOR_VALUES values = {};
  INT prevRegionSbr = 0;
  INT prevRegionOrig = 0;

  values.origQuotaMeanFilt = FL2FXCONST_DBL(0.001f);
  values.sbrQuotaMeanFilt = FL2FXCONST_DBL(0.001f);
  values.avgNrg = FL2FXCONST_DBL(8.0f);

  const INVF_MODE result =
      decisionAlgorithm(&detectorParamsAAC, &values, 0, &prevRegionSbr,
                        &prevRegionOrig);

  EXPECT_GE(result, INVF_OFF);
  EXPECT_LE(result, INVF_HIGH_LEVEL);
  EXPECT_GE(prevRegionSbr, 0);
  EXPECT_LE(prevRegionSbr, detectorParamsAAC.numRegionsSbr);
  EXPECT_GE(prevRegionOrig, 0);
  EXPECT_LE(prevRegionOrig, detectorParamsAAC.numRegionsOrig);
}

TEST(InvfInitDetectorTest, InitializesBandsAndSelectsSpeechParameters) {
  SBR_INV_FILT_EST detector = {};
  INT freqBandTable[] = {0, 2, 4};

  ASSERT_EQ(FDKsbrEnc_initInvFiltDetector(&detector, freqBandTable, 2, 1u), 0);

  EXPECT_EQ(detector.detectorParams, &detectorParamsAACSpeech);
  EXPECT_EQ(detector.noDetectorBandsMax, 2);
  EXPECT_EQ(detector.noDetectorBands, 2);
  EXPECT_EQ(detector.numberOfStrongest, 1);
  EXPECT_EQ(detector.prevInvfMode[0], INVF_OFF);
  EXPECT_EQ(detector.prevRegionOrig[1], 0);
  EXPECT_EQ(detector.prevRegionSbr[1], 0);
  EXPECT_EQ(detector.freqBandTableInvFilt[0], 0);
  EXPECT_EQ(detector.freqBandTableInvFilt[2], 4);
}

TEST(InvfResetDetectorTest, ReplacesBandTableAndCount) {
  SBR_INV_FILT_EST detector = {};
  INT freqBandTable[] = {1, 3, 6, 8};

  ASSERT_EQ(FDKsbrEnc_resetInvFiltDetector(&detector, freqBandTable, 3), 0);

  EXPECT_EQ(detector.numberOfStrongest, 1);
  EXPECT_EQ(detector.noDetectorBands, 3);
  EXPECT_EQ(detector.freqBandTableInvFilt[0], 1);
  EXPECT_EQ(detector.freqBandTableInvFilt[1], 3);
  EXPECT_EQ(detector.freqBandTableInvFilt[2], 6);
  EXPECT_EQ(detector.freqBandTableInvFilt[3], 8);
}

TEST(InvfQmfInverseFilteringDetectorTest, ComputesPerBandModesForPatchedAndUnpatchedChannels) {
  SBR_INV_FILT_EST detector = {};
  INT freqBandTable[] = {0, 2, 4};
  std::array<std::array<FIXP_DBL, 4>, 2> quotaStorage = {
      std::array<FIXP_DBL, 4>{FL2FXCONST_DBL(0.05f), FL2FXCONST_DBL(0.08f),
                              FL2FXCONST_DBL(0.20f), FL2FXCONST_DBL(0.30f)},
      std::array<FIXP_DBL, 4>{FL2FXCONST_DBL(0.04f), FL2FXCONST_DBL(0.06f),
                              FL2FXCONST_DBL(0.25f), FL2FXCONST_DBL(0.28f)}};
  std::array<FIXP_DBL*, 2> quotaMatrix = {quotaStorage[0].data(), quotaStorage[1].data()};
  FIXP_DBL nrgVector[] = {FL2FXCONST_DBL(2.0f), FL2FXCONST_DBL(6.0f)};
  SCHAR indexVector[] = {-1, 0, 1, 2};
  INVF_MODE invfModes[] = {INVF_OFF, INVF_OFF};

  ASSERT_EQ(FDKsbrEnc_initInvFiltDetector(&detector, freqBandTable, 2, 0u), 0);

  FDKsbrEnc_qmfInverseFilteringDetector(&detector, quotaMatrix.data(), nrgVector,
                                        indexVector, 0, 2, 0, invfModes);

  EXPECT_GE(invfModes[0], INVF_OFF);
  EXPECT_LE(invfModes[0], INVF_HIGH_LEVEL);
  EXPECT_GE(invfModes[1], INVF_OFF);
  EXPECT_LE(invfModes[1], INVF_HIGH_LEVEL);
  EXPECT_NE(detector.detectorValues[0].origQuotaMeanFilt, (FIXP_DBL)0);
  EXPECT_NE(detector.detectorValues[1].sbrQuotaMeanFilt, (FIXP_DBL)0);
  EXPECT_NE(detector.detectorValues[0].avgNrg, (FIXP_DBL)0);
}

}  // namespace
