#include <gtest/gtest.h>

#define FDKaacEnc_CalcBitsPerFrame FDKaacEnc_CalcBitsPerFrame_for_test
#define FDKaacEnc_CalcBitrate FDKaacEnc_CalcBitrate_for_test
#define FDKaacEnc_LimitBitrate FDKaacEnc_LimitBitrate_for_test
#define FDKaacEnc_GetVBRBitrate FDKaacEnc_GetVBRBitrate_for_test
#define FDKaacEnc_AdjustVBRBitrateMode FDKaacEnc_AdjustVBRBitrateMode_for_test
#define FDKaacEnc_GetBitReservoirState FDKaacEnc_GetBitReservoirState_for_test
#define FDKaacEnc_AacInitDefaultConfig FDKaacEnc_AacInitDefaultConfig_for_test
#define FDKaacEnc_Open FDKaacEnc_Open_for_test
#define FDKaacEnc_Initialize FDKaacEnc_Initialize_for_test
#define FDKaacEnc_EncodeFrame FDKaacEnc_EncodeFrame_for_test
#define FDKaacEnc_Close FDKaacEnc_Close_for_test
#include "../../libAACenc/src/aacenc.cpp"
#undef FDKaacEnc_CalcBitsPerFrame
#undef FDKaacEnc_CalcBitrate
#undef FDKaacEnc_LimitBitrate
#undef FDKaacEnc_GetVBRBitrate
#undef FDKaacEnc_AdjustVBRBitrateMode
#undef FDKaacEnc_GetBitReservoirState
#undef FDKaacEnc_AacInitDefaultConfig
#undef FDKaacEnc_Open
#undef FDKaacEnc_Initialize
#undef FDKaacEnc_EncodeFrame
#undef FDKaacEnc_Close

namespace {

TEST(FDKaacEncBitrateMathTest, ConvertsBetweenBitsPerFrameAndBitrateWithAndWithoutSharedShifts) {
  EXPECT_EQ(FDKaacEnc_CalcBitsPerFrame_for_test(128000, 1024, 48000), 2730);
  EXPECT_EQ(FDKaacEnc_CalcBitsPerFrame_for_test(96000, 1000, 44100), 2176);

  EXPECT_EQ(FDKaacEnc_CalcBitrate_for_test(2730, 1024, 48000), 127968);
  EXPECT_EQ(FDKaacEnc_CalcBitrate_for_test(2176, 1000, 44100), 95961);
}

TEST(FDKaacEncLimitBitrateTest, AppliesLowDelayFloorAndAverageBitsOutput) {
  INT average_bits = -1;
  const INT expected_floor = FDKaacEnc_CalcBitrate_for_test(288, 512, 32000);

  const INT limited = FDKaacEnc_LimitBitrate_for_test(
      nullptr, AOT_ER_AAC_LD, 32000, 512, 2, 2, 1000, 0, &average_bits,
      AACENC_BR_MODE_CBR, 1);

  EXPECT_EQ(limited, expected_floor);
  EXPECT_EQ(average_bits,
            FDKaacEnc_CalcBitsPerFrame_for_test(expected_floor, 512, 32000));
}

TEST(FDKaacEncLimitBitrateTest, ClampsToTransportBufferMaximumWithoutAverageBitsPointer) {
  const INT expected_max =
      FDKaacEnc_CalcBitrate_for_test(2 * MIN_BUFSIZE_PER_EFF_CHAN, 1024, 48000);

  const INT limited = FDKaacEnc_LimitBitrate_for_test(
      nullptr, AOT_AAC_LC, 48000, 1024, 2, 2, 2000000, 0, nullptr,
      AACENC_BR_MODE_CBR, 1);

  EXPECT_EQ(limited, expected_max);
}

TEST(FDKaacEncVbrBitrateTest, MapsMonoAndStereoModesAcrossQualityLevels) {
  EXPECT_EQ(FDKaacEnc_GetVBRBitrate_for_test(AACENC_BR_MODE_VBR_3, MODE_2),
            96000);
  EXPECT_EQ(FDKaacEnc_GetVBRBitrate_for_test(AACENC_BR_MODE_VBR_5, MODE_1),
            112000);
  EXPECT_EQ(FDKaacEnc_GetVBRBitrate_for_test(AACENC_BR_MODE_CBR, MODE_2), 0);
}

TEST(FDKaacEncAdjustVbrBitrateModeTest, KeepsDowngradesOrInvalidatesModesBasedOnRequestedBitrate) {
  EXPECT_EQ(FDKaacEnc_AdjustVBRBitrateMode_for_test(AACENC_BR_MODE_VBR_3, -1,
                                                    MODE_2),
            AACENC_BR_MODE_VBR_3);
  EXPECT_EQ(FDKaacEnc_AdjustVBRBitrateMode_for_test(AACENC_BR_MODE_CBR, -1,
                                                    MODE_2),
            AACENC_BR_MODE_INVALID);
  EXPECT_EQ(FDKaacEnc_AdjustVBRBitrateMode_for_test(AACENC_BR_MODE_VBR_5, 70000,
                                                    MODE_2),
            AACENC_BR_MODE_VBR_2);
  EXPECT_EQ(FDKaacEnc_AdjustVBRBitrateMode_for_test(AACENC_BR_MODE_VBR_2,
                                                    100000, MODE_2),
            AACENC_BR_MODE_VBR_2);
  EXPECT_EQ(FDKaacEnc_AdjustVBRBitrateMode_for_test(AACENC_BR_MODE_VBR_1, 1000,
                                                    MODE_2),
            AACENC_BR_MODE_INVALID);
}

TEST(FDKaacEncBitReservoirStateTest, ReportsReservoirPerBitrateModeAndAudioMuxOverride) {
  AAC_ENC encoder = {};
  QC_STATE qc_state = {};
  AACENC_CONFIG config = {};

  encoder.qcKernel = &qc_state;
  encoder.config = &config;
  encoder.channelMapping.nChannelsEff = 2;
  qc_state.bitResTot = 321;

  encoder.bitrateMode = AACENC_BR_MODE_CBR;
  EXPECT_EQ(FDKaacEnc_GetBitReservoirState_for_test(&encoder), 321);

  encoder.bitrateMode = AACENC_BR_MODE_VBR_2;
  EXPECT_EQ(FDKaacEnc_GetBitReservoirState_for_test(&encoder), FDK_INT_MAX);

  encoder.bitrateMode = AACENC_BR_MODE_SFR;
  EXPECT_EQ(FDKaacEnc_GetBitReservoirState_for_test(&encoder), 0);

  encoder.bitrateMode = AACENC_BR_MODE_CBR;
  encoder.config->audioMuxVersion = 2;
  EXPECT_EQ(FDKaacEnc_GetBitReservoirState_for_test(&encoder),
            2 * MIN_BUFSIZE_PER_EFF_CHAN);
}

TEST(FDKaacEncDefaultConfigTest, InitializesExpectedDefaults) {
  AACENC_CONFIG config = {};
  config.bitRate = 7;
  config.nChannels = 4;

  FDKaacEnc_AacInitDefaultConfig_for_test(&config);

  EXPECT_EQ(config.bitRate, -1);
  EXPECT_EQ(config.averageBits, -1);
  EXPECT_EQ(config.bitrateMode, AACENC_BR_MODE_CBR);
  EXPECT_EQ(config.bandWidth, 0);
  EXPECT_EQ(config.useTns, TNS_ENABLE_MASK);
  EXPECT_EQ(config.usePns, 1);
  EXPECT_EQ(config.useIS, 1);
  EXPECT_EQ(config.useMS, 1);
  EXPECT_EQ(config.framelength, -1);
  EXPECT_EQ(config.syntaxFlags, 0u);
  EXPECT_EQ(config.epConfig, -1);
  EXPECT_EQ(config.nSubFrames, 1);
  EXPECT_EQ(config.channelOrder, CH_ORDER_MPEG);
  EXPECT_EQ(config.channelMode, MODE_UNKNOWN);
  EXPECT_EQ(config.minBitsPerFrame, -1);
  EXPECT_EQ(config.maxBitsPerFrame, -1);
  EXPECT_EQ(config.audioMuxVersion, -1);
  EXPECT_EQ(config.downscaleFactor, 1u);
}

TEST(FDKaacEncLifecycleTest, OpenRejectsNullHandleAndCloseHandlesAllocatedInstance) {
  HANDLE_AAC_ENC handle = nullptr;

  EXPECT_EQ(FDKaacEnc_Open_for_test(nullptr, 1, 2, 1), AAC_ENC_INVALID_HANDLE);
  ASSERT_EQ(FDKaacEnc_Open_for_test(&handle, 1, 2, 1), AAC_ENC_OK);
  ASSERT_NE(handle, nullptr);
  EXPECT_EQ(handle->maxElements, 1);
  EXPECT_EQ(handle->maxChannels, 2);
  EXPECT_EQ(handle->maxFrames, 1);
  EXPECT_NE(handle->dynamic_RAM, nullptr);
  EXPECT_NE(handle->psyKernel, nullptr);
  EXPECT_NE(handle->qcKernel, nullptr);

  FDKaacEnc_Close_for_test(&handle);
  EXPECT_EQ(handle, nullptr);

  FDKaacEnc_Close_for_test(&handle);
  EXPECT_EQ(handle, nullptr);
}

TEST(FDKaacEncInitCheckAncillaryTest, RejectsNegativeExcessiveAndRatioViolations) {
  INT ancillary_bits = 0;

  EXPECT_EQ(FDKaacEnc_InitCheckAncillary(64000, 1024, -2, &ancillary_bits, 48000),
            AAC_ENC_UNSUPPORTED_ANC_BITRATE);
  EXPECT_EQ(FDKaacEnc_InitCheckAncillary(64000, 1024, MAX_ANCRATE, &ancillary_bits,
                                         48000),
            AAC_ENC_UNSUPPORTED_ANC_BITRATE);
  EXPECT_EQ(FDKaacEnc_InitCheckAncillary(64000, 1024, 10000, &ancillary_bits,
                                         48000),
            AAC_ENC_UNSUPPORTED_ANC_BITRATE);
}

TEST(FDKaacEncInitCheckAncillaryTest, DerivesAndAlignsAncillaryBitsForAutomaticAndExplicitRates) {
  INT ancillary_bits = 0;

  ASSERT_EQ(FDKaacEnc_InitCheckAncillary(64000, 1024, -1, &ancillary_bits, 48000),
            AAC_ENC_OK);
  EXPECT_EQ(ancillary_bits,
            FDKaacEnc_CalcBitsPerFrame_for_test(6400, 1024, 48000) & ~0x7);

  ASSERT_EQ(FDKaacEnc_InitCheckAncillary(250000, 1024, -1, &ancillary_bits, 48000),
            AAC_ENC_OK);
  EXPECT_EQ(ancillary_bits,
            FDKaacEnc_CalcBitsPerFrame_for_test(MAX_ANCRATE - 1, 1024, 48000) &
                ~0x7);

  ASSERT_EQ(FDKaacEnc_InitCheckAncillary(128000, 1024, 6000, &ancillary_bits, 48000),
            AAC_ENC_OK);
  EXPECT_EQ(ancillary_bits,
            FDKaacEnc_CalcBitsPerFrame_for_test(6000, 1024, 48000) & ~0x7);
}

}  // namespace
