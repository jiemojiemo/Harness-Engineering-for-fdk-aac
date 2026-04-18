#include <algorithm>
#include <array>

#include <gtest/gtest.h>

#define FDKsbrEnc_CalculateTonalityQuotas \
  FDKsbrEnc_CalculateTonalityQuotas_for_test
#define FDKsbrEnc_TonCorrParamExtr FDKsbrEnc_TonCorrParamExtr_for_test
#define FDKsbrEnc_CreateTonCorrParamExtr \
  FDKsbrEnc_CreateTonCorrParamExtr_for_test
#define FDKsbrEnc_InitTonCorrParamExtr \
  FDKsbrEnc_InitTonCorrParamExtr_for_test
#define FDKsbrEnc_ResetTonCorrParamExtr \
  FDKsbrEnc_ResetTonCorrParamExtr_for_test
#define FDKsbrEnc_DeleteTonCorrParamExtr \
  FDKsbrEnc_DeleteTonCorrParamExtr_for_test
#include "../../libSBRenc/src/ton_corr.cpp"
#undef FDKsbrEnc_CalculateTonalityQuotas
#undef FDKsbrEnc_TonCorrParamExtr
#undef FDKsbrEnc_CreateTonCorrParamExtr
#undef FDKsbrEnc_InitTonCorrParamExtr
#undef FDKsbrEnc_ResetTonCorrParamExtr
#undef FDKsbrEnc_DeleteTonCorrParamExtr

namespace {

struct ConfigTables {
  std::array<UCHAR, 5> master = {8, 12, 16, 20, 24};
  std::array<UCHAR, 5> low = {8, 12, 16, 20, 24};
  std::array<UCHAR, 9> high = {8, 10, 12, 14, 16, 18, 20, 22, 24};
};

SBR_CONFIG_DATA MakeConfig(ConfigTables& tables, UINT syntaxFlags = 0,
                           INT qmfSlots = NUMBER_TIME_SLOTS_2048) {
  SBR_CONFIG_DATA config = {};
  config.sbrSyntaxFlags = syntaxFlags;
  config.nSfb[LO] = static_cast<INT>(tables.low.size() - 1);
  config.nSfb[HI] = static_cast<INT>(tables.high.size() - 1);
  config.num_Master = static_cast<INT>(tables.master.size() - 1);
  config.sampleFreq = 48000;
  config.frameSize =
      (syntaxFlags & SBR_SYNTAX_LOW_DELAY) ? 512 : 1024;
  config.noQmfBands = 64;
  config.noQmfSlots = qmfSlots;
  config.freqBandTable[LOW_RES] = tables.low.data();
  config.freqBandTable[HIGH_RES] = tables.high.data();
  config.v_k_master = tables.master.data();
  return config;
}

SBR_FRAME_INFO MakeNoiseFrameInfo(INT endBorder = NUMBER_TIME_SLOTS_2048) {
  SBR_FRAME_INFO frameInfo = {};
  frameInfo.nEnvelopes = 1;
  frameInfo.borders[0] = 0;
  frameInfo.borders[1] = endBorder;
  frameInfo.freqRes[0] = FREQ_RES_HIGH;
  frameInfo.nNoiseEnvelopes = 1;
  frameInfo.bordersNoise[0] = 0;
  frameInfo.bordersNoise[1] = endBorder;
  return frameInfo;
}

class TonCorrFixture : public ::testing::Test {
 protected:
  SBR_TON_CORR_EST tonCorr = {};

  void TearDown() override {
    FDKsbrEnc_DeleteTonCorrParamExtr_for_test(&tonCorr);
  }

  void Create() {
    ASSERT_EQ(FDKsbrEnc_CreateTonCorrParamExtr_for_test(&tonCorr, 0), 0);
  }
};

TEST(TonCorrFindClosestEntryTest, HandlesBoundsAndDirectionalLookup) {
  UCHAR master[] = {4, 8, 12, 16};

  EXPECT_EQ(findClosestEntry(2, master, 3, 1), 4);
  EXPECT_EQ(findClosestEntry(20, master, 3, 1), 16);
  EXPECT_EQ(findClosestEntry(9, master, 3, 1), 12);
  EXPECT_EQ(findClosestEntry(9, master, 3, 0), 8);
}

TEST(TonCorrResetPatchTest, BuildsPatchAndIndexVectorWithGuardBand) {
  SBR_TON_CORR_EST tonCorr = {};
  tonCorr.guard = 1;
  tonCorr.shiftStartSb = 1;
  UCHAR master[] = {4, 8, 12, 16, 20};

  ASSERT_EQ(resetPatch(&tonCorr, 0, 8, master, 4, 48000, 64), 0);

  ASSERT_GT(tonCorr.noOfPatches, 0);
  EXPECT_LT(tonCorr.patchParam[0].guardStartBand,
            tonCorr.patchParam[0].targetStartBand);
  EXPECT_EQ(tonCorr.indexVector[0], 0);
  EXPECT_EQ(tonCorr.indexVector[tonCorr.patchParam[0].guardStartBand], -1);
  EXPECT_GT(tonCorr.patchParam[0].numBandsInPatch, 0);
}

TEST(TonCorrResetPatchTest, AppliesXposControlToFirstPatch) {
  SBR_TON_CORR_EST tonCorr = {};
  tonCorr.shiftStartSb = 1;
  UCHAR master[] = {4, 8, 12, 16, 20};

  ASSERT_EQ(resetPatch(&tonCorr, 1, 8, master, 4, 48000, 64), 0);
  EXPECT_EQ(tonCorr.patchParam[0].guardStartBand, 8);
  EXPECT_EQ(tonCorr.patchParam[0].targetStartBand, 8);
  EXPECT_GT(tonCorr.patchParam[0].numBandsInPatch, 0);
}

TEST_F(TonCorrFixture, InitConfiguresLcLowDelayAndRejectsUnsupportedSlots) {
  Create();
  ConfigTables tables;
  SBR_CONFIG_DATA config = MakeConfig(tables);

  ASSERT_EQ(FDKsbrEnc_InitTonCorrParamExtr_for_test(
                1024, &tonCorr, &config, NUMBER_TIME_SLOTS_2048, 0, 6, 0, 0,
                0),
            0);
  EXPECT_EQ(tonCorr.lpcLength[0], 16 - LPC_ORDER);
  EXPECT_EQ(tonCorr.lpcLength[1], 16 - LPC_ORDER);
  EXPECT_EQ(tonCorr.numberOfEstimates, NO_OF_ESTIMATES_LC);
  EXPECT_EQ(tonCorr.numberOfEstimatesPerFrame, 1u);
  EXPECT_EQ(tonCorr.transientPosOffset, FRAME_MIDDLE_SLOT_2048);
  EXPECT_GT(tonCorr.noOfPatches, 0);
  EXPECT_EQ(tonCorr.sbrNoiseFloorEstimate.noNoiseBands, 1);
  EXPECT_EQ(tonCorr.sbrInvFilt.noDetectorBands, 1);

  EXPECT_EQ(FDKsbrEnc_InitTonCorrParamExtr_for_test(
                1024, &tonCorr, &config, NUMBER_TIME_SLOTS_1152, 0, 6, 0, 0,
                0),
            -1);

  config = MakeConfig(tables, SBR_SYNTAX_LOW_DELAY, NUMBER_TIME_SLOTS_2048);
  ASSERT_EQ(FDKsbrEnc_InitTonCorrParamExtr_for_test(
                512, &tonCorr, &config, NUMBER_TIME_SLOTS_2048, 0, 6, 0, 0,
                1),
            0);
  EXPECT_EQ(tonCorr.lpcLength[0], 8 - LPC_ORDER);
  EXPECT_EQ(tonCorr.lpcLength[1], 8 - LPC_ORDER);
  EXPECT_EQ(tonCorr.numberOfEstimates, NO_OF_ESTIMATES_LD);
  EXPECT_EQ(tonCorr.numberOfEstimatesPerFrame, 2u);

  config = MakeConfig(tables, SBR_SYNTAX_LOW_DELAY, NUMBER_TIME_SLOTS_1920);
  ASSERT_EQ(FDKsbrEnc_InitTonCorrParamExtr_for_test(
                512, &tonCorr, &config, NUMBER_TIME_SLOTS_1920, 0, 6, 0, 0,
                1),
            0);
  EXPECT_EQ(tonCorr.lpcLength[1], 7 - LPC_ORDER);
}

TEST_F(TonCorrFixture, ResetRefreshesPatchNoiseAndInverseFilterState) {
  Create();
  ConfigTables tables;
  SBR_CONFIG_DATA config = MakeConfig(tables);
  ASSERT_EQ(FDKsbrEnc_InitTonCorrParamExtr_for_test(
                1024, &tonCorr, &config, NUMBER_TIME_SLOTS_2048, 0, 6, 0, 0,
                0),
            0);

  ConfigTables resetTables;
  resetTables.low = {10, 14, 18, 22, 26};
  resetTables.high = {10, 12, 14, 16, 18, 20, 22, 24, 26};
  resetTables.master = {10, 14, 18, 22, 26};
  UCHAR* freqTables[] = {resetTables.low.data(), resetTables.high.data()};
  INT nSfb[] = {static_cast<INT>(resetTables.low.size() - 1),
                static_cast<INT>(resetTables.high.size() - 1)};

  ASSERT_EQ(FDKsbrEnc_ResetTonCorrParamExtr_for_test(
                &tonCorr, 1, resetTables.low[0], resetTables.master.data(),
                static_cast<INT>(resetTables.master.size() - 1), 48000,
                freqTables, nSfb, 64),
            0);

  EXPECT_GT(tonCorr.noOfPatches, 0);
  EXPECT_EQ(tonCorr.sbrNoiseFloorEstimate.freqBandTableQmf[0],
            resetTables.low[0]);
  EXPECT_EQ(tonCorr.sbrInvFilt.freqBandTableInvFilt[0], resetTables.low[0]);
  EXPECT_EQ(tonCorr.sbrMissingHarmonicsDetector.nSfb,
            static_cast<INT>(resetTables.high.size() - 1));
}

TEST_F(TonCorrFixture, ParamExtractionTracksTransientAndClearsNonLcHarmonics) {
  Create();
  ConfigTables tables;
  SBR_CONFIG_DATA config = MakeConfig(tables);
  ASSERT_EQ(FDKsbrEnc_InitTonCorrParamExtr_for_test(
                1024, &tonCorr, &config, NUMBER_TIME_SLOTS_2048, 0, 6, 0, 0,
                0),
            0);

  for (UINT est = 0; est < tonCorr.numberOfEstimates; ++est) {
    for (int band = 0; band < 64; ++band) {
      tonCorr.quotaMatrix[est][band] =
          (band & 1) ? FL2FXCONST_DBL(0.05f) : FL2FXCONST_DBL(0.20f);
    }
    tonCorr.nrgVector[est] = FL2FXCONST_DBL(0.25f);
  }
  for (int band = 0; band < 64; ++band) {
    tonCorr.indexVector[band] = static_cast<SCHAR>(std::min(band, 19));
  }
  tonCorr.switchInverseFilt = 0;

  std::array<INVF_MODE, MAX_NUM_NOISE_COEFFS> invfModes = {};
  std::array<FIXP_DBL, MAX_NUM_NOISE_VALUES> noiseLevels = {};
  INT missingHarmonicFlag = 99;
  std::array<UCHAR, MAX_FREQ_COEFFS> missingHarmonicsIndex = {};
  std::array<UCHAR, MAX_FREQ_COEFFS> envelopeCompensation = {};
  missingHarmonicsIndex.fill(7);
  UCHAR transientInfo[] = {20, 1};
  SBR_FRAME_INFO frameInfo = MakeNoiseFrameInfo();

  FDKsbrEnc_TonCorrParamExtr_for_test(
      &tonCorr, invfModes.data(), noiseLevels.data(), &missingHarmonicFlag,
      missingHarmonicsIndex.data(), envelopeCompensation.data(), &frameInfo,
      transientInfo, tables.high.data(), config.nSfb[HI], XPOS_MDCT, 0);

  EXPECT_EQ(missingHarmonicFlag, 0);
  EXPECT_EQ(missingHarmonicsIndex[0], 0);
  EXPECT_EQ(missingHarmonicsIndex[config.nSfb[HI] - 1], 0);
  EXPECT_EQ(tonCorr.transientNextFrame, 1);
  EXPECT_NE(noiseLevels[0], (FIXP_DBL)0);
}

TEST(TonCorrQuotasTest, CalculatesZeroAndActiveInputPaths) {
  SBR_TON_CORR_EST tonCorr = {};
  std::array<std::array<FIXP_DBL, 64>, MAX_NO_OF_ESTIMATES> quotaRows = {};
  std::array<std::array<INT, 64>, MAX_NO_OF_ESTIMATES> signRows = {};
  for (int i = 0; i < MAX_NO_OF_ESTIMATES; ++i) {
    tonCorr.quotaMatrix[i] = quotaRows[i].data();
    tonCorr.signMatrix[i] = signRows[i].data();
  }
  tonCorr.startIndexMatrix = 1;
  tonCorr.numberOfEstimates = 2;
  tonCorr.numberOfEstimatesPerFrame = 1;
  tonCorr.move = 1;
  tonCorr.noQmfChannels = 4;
  tonCorr.bufferLength = 8;
  tonCorr.stepSize = 4;
  tonCorr.lpcLength[0] = 4;
  tonCorr.lpcLength[1] = 4;
  tonCorr.nextSample = LPC_ORDER;
  quotaRows[1][0] = FL2FXCONST_DBL(0.25f);
  signRows[1][0] = 1;
  tonCorr.nrgVector[1] = FL2FXCONST_DBL(0.5f);

  std::array<std::array<FIXP_DBL, 16>, 8> realRows = {};
  std::array<std::array<FIXP_DBL, 16>, 8> imagRows = {};
  std::array<FIXP_DBL*, 8> realPtrs = {};
  std::array<FIXP_DBL*, 8> imagPtrs = {};
  for (size_t i = 0; i < realRows.size(); ++i) {
    realPtrs[i] = realRows[i].data();
    imagPtrs[i] = imagRows[i].data();
  }

  FDKsbrEnc_CalculateTonalityQuotas_for_test(&tonCorr, realPtrs.data(),
                                             imagPtrs.data(), 2, 0);
  EXPECT_EQ(quotaRows[0][0], FL2FXCONST_DBL(0.25f));
  EXPECT_EQ(signRows[0][0], 1);
  EXPECT_EQ(quotaRows[1][0], (FIXP_DBL)0);
  EXPECT_EQ(signRows[1][0], 0);

  const FIXP_DBL pattern[] = {
      FL2FXCONST_DBL(0.02f), FL2FXCONST_DBL(0.05f),
      FL2FXCONST_DBL(0.10f), FL2FXCONST_DBL(0.16f),
      FL2FXCONST_DBL(0.25f), FL2FXCONST_DBL(0.18f),
      FL2FXCONST_DBL(0.09f), FL2FXCONST_DBL(0.03f)};
  for (size_t slot = 0; slot < realRows.size(); ++slot) {
    for (size_t band = 0; band < realRows[slot].size(); ++band) {
      realRows[slot][band] = pattern[(slot + band) % 8];
      imagRows[slot][band] = pattern[(slot * 3 + band) % 8] >> 1;
    }
  }
  tonCorr.startIndexMatrix = 0;
  tonCorr.move = 0;
  tonCorr.nrgVector[0] = 0;
  tonCorr.nrgVectorFreq[0] = 0;

  FDKsbrEnc_CalculateTonalityQuotas_for_test(&tonCorr, realPtrs.data(),
                                             imagPtrs.data(), 2, 0);
  EXPECT_NE(tonCorr.nrgVector[0], (FIXP_DBL)0);
  EXPECT_NE(tonCorr.nrgVectorFreq[0], (FIXP_DBL)0);
}

}  // namespace
