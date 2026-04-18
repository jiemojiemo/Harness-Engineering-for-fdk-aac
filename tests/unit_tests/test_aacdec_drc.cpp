#include <gtest/gtest.h>

#include "aacdec_drc.h"
#include "aacdecoder_lib.h"

namespace {

class AacDrcTest : public ::testing::Test {
 protected:
  CDrcInfo drc = {};

  void SetUp() override { aacDecoder_drcInit(&drc); }
};

TEST(AacDrcInitTest, InitAcceptsNullHandle) { aacDecoder_drcInit(nullptr); }

TEST(AacDrcInitTest, InitSetsDocumentedDefaults) {
  CDrcInfo drc = {};

  aacDecoder_drcInit(&drc);

  EXPECT_EQ(drc.enable, 0);
  EXPECT_EQ(drc.numThreads, 0);
  EXPECT_EQ(drc.params.bsDelayEnable, 0);
  EXPECT_EQ(drc.params.targetRefLevel, 96);
  EXPECT_EQ(drc.params.expiryFrame, AACDEC_DRC_DFLT_EXPIRY_FRAMES);
  EXPECT_EQ(drc.params.applyHeavyCompression, 0);
  EXPECT_EQ(drc.params.defaultPresentationMode, DISABLED_PARAMETER_HANDLING);
  EXPECT_EQ(drc.params.encoderTargetLevel, 127);
  EXPECT_EQ(drc.progRefLevel, 96);
  EXPECT_EQ(drc.progRefLevelPresent, 0);
  EXPECT_EQ(drc.presMode, -1);
  EXPECT_EQ(drc.additionalGainPrev, AACDEC_DRC_GAIN_INIT_VALUE);
  EXPECT_EQ(drc.additionalGainFilterState, AACDEC_DRC_GAIN_INIT_VALUE);
  EXPECT_EQ(drc.additionalGainFilterState1, AACDEC_DRC_GAIN_INIT_VALUE);
}

TEST_F(AacDrcTest, DisableClearsRuntimeSwitches) {
  drc.enable = 1;
  drc.applyExtGain = 1;
  drc.progRefLevelPresent = 1;

  aacDecoder_drcDisable(&drc);

  EXPECT_EQ(drc.enable, 0);
  EXPECT_EQ(drc.applyExtGain, 0);
  EXPECT_EQ(drc.progRefLevelPresent, 0);
}

TEST_F(AacDrcTest, ResetRestoresAdditionalGainState) {
  drc.applyExtGain = 1;
  drc.additionalGainPrev = 0;
  drc.additionalGainFilterState = 0;
  drc.additionalGainFilterState1 = 0;

  aacDecoder_drcReset(&drc);

  EXPECT_EQ(drc.applyExtGain, 0);
  EXPECT_EQ(drc.additionalGainPrev, AACDEC_DRC_GAIN_INIT_VALUE);
  EXPECT_EQ(drc.additionalGainFilterState, AACDEC_DRC_GAIN_INIT_VALUE);
  EXPECT_EQ(drc.additionalGainFilterState1, AACDEC_DRC_GAIN_INIT_VALUE);
}

TEST(AacDrcChannelDataTest, InitAcceptsNullChannelData) {
  aacDecoder_drcInitChannelData(nullptr);
}

TEST(AacDrcChannelDataTest, InitSetsSingleFullBandUnknownPayload) {
  CDrcChannelData channel = {};
  channel.expiryCount = 9;
  channel.numBands = 3;
  channel.bandTop[0] = 7;
  channel.drcValue[0] = 123;
  channel.drcInterpolationScheme = 4;
  channel.drcDataType = MPEG_DRC_EXT_DATA;

  aacDecoder_drcInitChannelData(&channel);

  EXPECT_EQ(channel.expiryCount, 0U);
  EXPECT_EQ(channel.numBands, 1U);
  EXPECT_EQ(channel.bandTop[0], 255U);
  EXPECT_EQ(channel.drcValue[0], 0);
  EXPECT_EQ(channel.drcInterpolationScheme, 0);
  EXPECT_EQ(channel.drcDataType, UNKNOWN_PAYLOAD);
}

TEST(AacDrcSetParamTest, RejectsOutOfRangeValuesBeforeCheckingHandle) {
  EXPECT_EQ(aacDecoder_drcSetParam(nullptr, DRC_CUT_SCALE, -1),
            AAC_DEC_SET_PARAM_FAIL);
  EXPECT_EQ(aacDecoder_drcSetParam(nullptr, DRC_BOOST_SCALE, 128),
            AAC_DEC_SET_PARAM_FAIL);
  EXPECT_EQ(aacDecoder_drcSetParam(nullptr, TARGET_REF_LEVEL, 128),
            AAC_DEC_SET_PARAM_FAIL);
  EXPECT_EQ(aacDecoder_drcSetParam(nullptr, APPLY_HEAVY_COMPRESSION, 2),
            AAC_DEC_SET_PARAM_FAIL);
  EXPECT_EQ(
      aacDecoder_drcSetParam(nullptr, DEFAULT_PRESENTATION_MODE, 3),
      AAC_DEC_SET_PARAM_FAIL);
  EXPECT_EQ(aacDecoder_drcSetParam(nullptr, ENCODER_TARGET_LEVEL, -1),
            AAC_DEC_SET_PARAM_FAIL);
  EXPECT_EQ(aacDecoder_drcSetParam(nullptr, DRC_BS_DELAY, 2),
            AAC_DEC_SET_PARAM_FAIL);
  EXPECT_EQ(aacDecoder_drcSetParam(nullptr, static_cast<AACDEC_DRC_PARAM>(99),
                                   0),
            AAC_DEC_SET_PARAM_FAIL);
}

TEST(AacDrcSetParamTest, RejectsNullHandleForValidValues) {
  EXPECT_EQ(aacDecoder_drcSetParam(nullptr, DRC_CUT_SCALE, 0),
            AAC_DEC_INVALID_HANDLE);
  EXPECT_EQ(aacDecoder_drcSetParam(nullptr, DRC_BOOST_SCALE, 0),
            AAC_DEC_INVALID_HANDLE);
  EXPECT_EQ(aacDecoder_drcSetParam(nullptr, TARGET_REF_LEVEL, 0),
            AAC_DEC_INVALID_HANDLE);
  EXPECT_EQ(aacDecoder_drcSetParam(nullptr, APPLY_HEAVY_COMPRESSION, 0),
            AAC_DEC_INVALID_HANDLE);
  EXPECT_EQ(aacDecoder_drcSetParam(nullptr, DEFAULT_PRESENTATION_MODE, 0),
            AAC_DEC_INVALID_HANDLE);
  EXPECT_EQ(aacDecoder_drcSetParam(nullptr, ENCODER_TARGET_LEVEL, 0),
            AAC_DEC_INVALID_HANDLE);
  EXPECT_EQ(aacDecoder_drcSetParam(nullptr, DRC_BS_DELAY, 0),
            AAC_DEC_INVALID_HANDLE);
  EXPECT_EQ(aacDecoder_drcSetParam(nullptr, DRC_DATA_EXPIRY_FRAME, 0),
            AAC_DEC_INVALID_HANDLE);
  EXPECT_EQ(aacDecoder_drcSetParam(nullptr, MAX_OUTPUT_CHANNELS, 2),
            AAC_DEC_INVALID_HANDLE);
}

TEST_F(AacDrcTest, SetParamStoresScalingAndPresentationSettings) {
  EXPECT_EQ(aacDecoder_drcSetParam(&drc, DRC_CUT_SCALE, 64), AAC_DEC_OK);
  EXPECT_EQ(aacDecoder_drcSetParam(&drc, DRC_BOOST_SCALE, 32), AAC_DEC_OK);
  EXPECT_EQ(aacDecoder_drcSetParam(&drc, APPLY_HEAVY_COMPRESSION, 1),
            AAC_DEC_OK);
  EXPECT_EQ(aacDecoder_drcSetParam(&drc, DEFAULT_PRESENTATION_MODE,
                                   AAC_DRC_PRESENTATION_MODE_2_DEFAULT),
            AAC_DEC_OK);

  EXPECT_GT(drc.params.usrCut, 0);
  EXPECT_GT(drc.params.usrBoost, 0);
  EXPECT_EQ(drc.params.usrApplyHeavyCompression, 1);
  EXPECT_EQ(drc.params.defaultPresentationMode, DRC_PRESENTATION_MODE_2);
  EXPECT_EQ(drc.update, 1);
}

TEST_F(AacDrcTest, SetParamStoresReferenceDelayExpiryAndOutputSettings) {
  drc.update = 0;

  EXPECT_EQ(aacDecoder_drcSetParam(&drc, TARGET_REF_LEVEL, 80), AAC_DEC_OK);
  EXPECT_EQ(drc.params.targetRefLevel, 80);
  EXPECT_EQ(drc.progRefLevel, 80);
  EXPECT_EQ(drc.update, 1);

  drc.update = 0;
  EXPECT_EQ(aacDecoder_drcSetParam(&drc, TARGET_REF_LEVEL, -1), AAC_DEC_OK);
  EXPECT_EQ(drc.params.targetRefLevel, -1);
  EXPECT_EQ(drc.update, 0);

  EXPECT_EQ(aacDecoder_drcSetParam(&drc, ENCODER_TARGET_LEVEL, 70), AAC_DEC_OK);
  EXPECT_EQ(aacDecoder_drcSetParam(&drc, DRC_BS_DELAY, 1), AAC_DEC_OK);
  EXPECT_EQ(aacDecoder_drcSetParam(&drc, DRC_DATA_EXPIRY_FRAME, -4),
            AAC_DEC_OK);
  EXPECT_EQ(aacDecoder_drcSetParam(&drc, MAX_OUTPUT_CHANNELS, 6), AAC_DEC_OK);

  EXPECT_EQ(drc.params.encoderTargetLevel, 70);
  EXPECT_EQ(drc.params.bsDelayEnable, 1);
  EXPECT_EQ(drc.params.expiryFrame, 0U);
  EXPECT_EQ(drc.numOutChannels, 6);
}

TEST_F(AacDrcTest, GetInfoExportsPresentationAndReferenceLevelWhenPresent) {
  drc.presMode = DRC_PRESENTATION_MODE_1;
  drc.progRefLevel = 88;
  drc.progRefLevelPresent = 1;
  SCHAR presMode = 0;
  SCHAR progRefLevel = 0;

  aacDecoder_drcGetInfo(&drc, &presMode, &progRefLevel);

  EXPECT_EQ(presMode, DRC_PRESENTATION_MODE_1);
  EXPECT_EQ(progRefLevel, 88);
}

TEST_F(AacDrcTest, GetInfoReportsMinusOneWhenReferenceLevelIsAbsent) {
  drc.presMode = DRC_PRESENTATION_MODE_2;
  drc.progRefLevel = 88;
  drc.progRefLevelPresent = 0;
  SCHAR presMode = 0;
  SCHAR progRefLevel = 0;

  aacDecoder_drcGetInfo(&drc, &presMode, &progRefLevel);
  aacDecoder_drcGetInfo(nullptr, &presMode, &progRefLevel);
  aacDecoder_drcGetInfo(&drc, nullptr, nullptr);

  EXPECT_EQ(presMode, DRC_PRESENTATION_MODE_2);
  EXPECT_EQ(progRefLevel, -1);
}

}  // namespace
