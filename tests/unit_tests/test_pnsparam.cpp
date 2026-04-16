#include <array>

#include <gtest/gtest.h>

#include "pnsparam.h"

namespace {

constexpr std::array<INT, 7> kBandOffsets = {0, 1, 2, 3, 4, 5, 6};

NOISEPARAMS MakeNoiseParamsWithSentinels() {
  NOISEPARAMS params = {};
  params.startSfb = -7;
  params.detectionAlgorithmFlags = 0xABCD;
  params.tnsGainThreshold = -11;
  params.minSfbWidth = -13;
  params.powDistPSDcurve[0] = -1;
  return params;
}

}  // namespace

TEST(FDKaacEncLookUpPnsUseTest, SelectsMonoAndStereoTables) {
  EXPECT_EQ(FDKaacEnc_lookUpPnsUse(25000, 22050, 1, 0), 2);
  EXPECT_EQ(FDKaacEnc_lookUpPnsUse(25000, 22050, 2, 0), 3);
}

TEST(FDKaacEncLookUpPnsUseTest, ReadsEverySupportedSampleRateColumn) {
  EXPECT_EQ(FDKaacEnc_lookUpPnsUse(35000, 16000, 2, 0), 0);
  EXPECT_EQ(FDKaacEnc_lookUpPnsUse(35000, 22050, 2, 0), 7);
  EXPECT_EQ(FDKaacEnc_lookUpPnsUse(35000, 24000, 2, 0), 6);
  EXPECT_EQ(FDKaacEnc_lookUpPnsUse(35000, 32000, 2, 0), 6);
  EXPECT_EQ(FDKaacEnc_lookUpPnsUse(35000, 44100, 2, 0), 5);
  EXPECT_EQ(FDKaacEnc_lookUpPnsUse(35000, 48000, 2, 0), 5);
}

TEST(FDKaacEncLookUpPnsUseTest, UsesLowComplexityTableAndDefaultRateFallback) {
  EXPECT_EQ(FDKaacEnc_lookUpPnsUse(30000, 48000, 2, 1), 2);
  EXPECT_EQ(FDKaacEnc_lookUpPnsUse(48000, 12345, 2, 1), 4);
  EXPECT_EQ(FDKaacEnc_lookUpPnsUse(48000, 12345, 2, 0), 0);
}

TEST(FDKaacEncLookUpPnsUseTest, RejectsBitrateAboveKnownRanges) {
  EXPECT_EQ(FDKaacEnc_lookUpPnsUse(1000000, 48000, 2, 0), PNS_TABLE_ERROR);
  EXPECT_EQ(FDKaacEnc_lookUpPnsUse(1000000, 48000, 2, 1), PNS_TABLE_ERROR);
}

TEST(FDKaacEncGetPnsParamTest, LeavesDisabledPnsUntouched) {
  NOISEPARAMS params = MakeNoiseParamsWithSentinels();
  INT usePns = 0;

  const AAC_ENCODER_ERROR error = FDKaacEnc_GetPnsParam(
      &params, 35000, 44100, 6, kBandOffsets.data(), &usePns, 2, 0);

  EXPECT_EQ(error, AAC_ENC_OK);
  EXPECT_EQ(usePns, 0);
  EXPECT_EQ(params.startSfb, -7);
  EXPECT_EQ(params.detectionAlgorithmFlags, 0xABCD);
  EXPECT_EQ(params.tnsGainThreshold, -11);
  EXPECT_EQ(params.minSfbWidth, -13);
  EXPECT_EQ(params.powDistPSDcurve[0], -1);
}

TEST(FDKaacEncGetPnsParamTest, DisablesPnsWhenLookupSelectsOffLevel) {
  NOISEPARAMS params = {};
  INT usePns = 1;

  const AAC_ENCODER_ERROR error = FDKaacEnc_GetPnsParam(
      &params, 70000, 48000, 6, kBandOffsets.data(), &usePns, 1, 0);

  EXPECT_EQ(error, AAC_ENC_OK);
  EXPECT_EQ(usePns, 0);
}

TEST(FDKaacEncGetPnsParamTest, ReturnsErrorWhenNonLowComplexityLookupFails) {
  NOISEPARAMS params = {};
  INT usePns = 1;

  const AAC_ENCODER_ERROR error = FDKaacEnc_GetPnsParam(
      &params, 1000000, 48000, 6, kBandOffsets.data(), &usePns, 2, 0);

  EXPECT_EQ(error, AAC_ENC_PNS_TABLE_ERROR);
  EXPECT_EQ(usePns, 1);
}

TEST(FDKaacEncGetPnsParamTest, ReturnsErrorWhenLowComplexityLookupFails) {
  NOISEPARAMS params = {};
  INT usePns = 1;

  const AAC_ENCODER_ERROR error = FDKaacEnc_GetPnsParam(
      &params, 1000000, 48000, 6, kBandOffsets.data(), &usePns, 2, 1);

  EXPECT_EQ(error, AAC_ENC_PNS_TABLE_ERROR);
  EXPECT_EQ(usePns, 1);
}

TEST(FDKaacEncGetPnsParamTest, FillsNonLowComplexityParameters) {
  NOISEPARAMS params = {};
  INT usePns = 1;

  const AAC_ENCODER_ERROR error = FDKaacEnc_GetPnsParam(
      &params, 35000, 44100, 6, kBandOffsets.data(), &usePns, 2, 0);

  EXPECT_EQ(error, AAC_ENC_OK);
  EXPECT_EQ(usePns, 1);
  EXPECT_EQ(params.startSfb, 1);
  EXPECT_EQ(params.minSfbWidth, 8);
  EXPECT_EQ(params.tnsGainThreshold, 1100);
  EXPECT_EQ(params.tnsPNSGainThreshold, 1400);
  EXPECT_TRUE(params.detectionAlgorithmFlags & USE_POWER_DISTRIBUTION);
  EXPECT_TRUE(params.detectionAlgorithmFlags & USE_PSYCH_TONALITY);
  EXPECT_TRUE(params.detectionAlgorithmFlags & USE_TNS_GAIN_THR);
  EXPECT_TRUE(params.detectionAlgorithmFlags & USE_TNS_PNS);
  EXPECT_TRUE(params.detectionAlgorithmFlags & JUST_LONG_WINDOW);
  EXPECT_GT(params.powDistPSDcurve[0], 0);
}

TEST(FDKaacEncGetPnsParamTest, FillsLowComplexityParameters) {
  NOISEPARAMS params = {};
  INT usePns = 1;

  const AAC_ENCODER_ERROR error = FDKaacEnc_GetPnsParam(
      &params, 48000, 48000, 6, kBandOffsets.data(), &usePns, 1, 1);

  EXPECT_EQ(error, AAC_ENC_OK);
  EXPECT_EQ(usePns, 1);
  EXPECT_EQ(params.startSfb, 1);
  EXPECT_EQ(params.minSfbWidth, 16);
  EXPECT_EQ(params.tnsGainThreshold, 1410);
  EXPECT_EQ(params.tnsPNSGainThreshold, 1400);
  EXPECT_TRUE(params.detectionAlgorithmFlags & IS_LOW_COMPLEXITY);
  EXPECT_TRUE(params.detectionAlgorithmFlags & USE_POWER_DISTRIBUTION);
  EXPECT_TRUE(params.detectionAlgorithmFlags & USE_PSYCH_TONALITY);
  EXPECT_TRUE(params.detectionAlgorithmFlags & USE_TNS_GAIN_THR);
  EXPECT_TRUE(params.detectionAlgorithmFlags & USE_TNS_PNS);
  EXPECT_TRUE(params.detectionAlgorithmFlags & JUST_LONG_WINDOW);
  EXPECT_GT(params.powDistPSDcurve[0], 0);
}
