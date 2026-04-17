#include <array>

#include <gtest/gtest.h>

#include "../../libDRCdec/src/drcDec_types.h"
#include "../../libDRCdec/src/drcDec_gainDecoder.h"
#include "../../libDRCdec/src/drcDec_tools.h"

namespace {

constexpr int kFrameSize = 256;

void SetBaseInstruction(DRC_INSTRUCTIONS_UNI_DRC* instruction, SCHAR drcSetId,
                        SCHAR gainSetIndex, UCHAR downmixId) {
  instruction->drcSetId = drcSetId;
  instruction->drcLocation = LOCATION_SELECTED;
  instruction->drcChannelCount = 2;
  instruction->nDrcChannelGroups = 1;
  instruction->gainSetIndex[0] = gainSetIndex;
  instruction->gainSetIndex[1] = gainSetIndex;
  instruction->gainSetIndexForChannelGroup[0] = gainSetIndex;
  instruction->drcApplyToDownmix = 1;
  instruction->downmixIdCount = 1;
  instruction->downmixId[0] = downmixId;
}

void SetBaseCoefficient(DRC_COEFFICIENTS_UNI_DRC* coefficient,
                        UCHAR gainSequenceCount) {
  coefficient->drcLocation = LOCATION_SELECTED;
  coefficient->gainSetCount = gainSequenceCount;
  coefficient->gainSequenceCount = gainSequenceCount;
  for (UCHAR i = 0; i < gainSequenceCount; ++i) {
    coefficient->gainSet[i].bandCount = 1;
  }
}

class DrcGainDecoderPublicApiTest : public ::testing::Test {
 protected:
  void SetUp() override {
    ASSERT_EQ(drcDec_GainDecoder_Open(&gainDec_), DE_OK);
  }

  void TearDown() override { drcDec_GainDecoder_Close(&gainDec_); }

  void ConfigureBasicDecoder() {
    ASSERT_EQ(drcDec_GainDecoder_SetParam(gainDec_, GAIN_DEC_FRAME_SIZE,
                                          kFrameSize),
              DE_OK);
    ASSERT_EQ(drcDec_GainDecoder_SetParam(gainDec_, GAIN_DEC_SAMPLE_RATE,
                                          48000),
              DE_OK);
    ASSERT_EQ(drcDec_GainDecoder_Init(gainDec_), DE_OK);
  }

  void ConfigureSingleSelectedDrc() {
    ConfigureBasicDecoder();

    config_.drcInstructionsCountInclVirtual = 1;
    config_.drcInstructionsUniDrcCount = 1;
    config_.drcCoefficientsUniDrcCount = 1;
    SetBaseInstruction(&config_.drcInstructionsUniDrc[0], 1, 0,
                       DOWNMIX_ID_BASE_LAYOUT);
    SetBaseCoefficient(&config_.drcCoefficientsUniDrc[0], 1);

    const SCHAR selectedDrcSetIds[] = {1};
    const UCHAR selectedDownmixIds[] = {DOWNMIX_ID_BASE_LAYOUT};
    ASSERT_EQ(drcDec_GainDecoder_Config(gainDec_, &config_, 1,
                                        selectedDrcSetIds, selectedDownmixIds),
              DE_OK);
  }

  HANDLE_DRC_GAIN_DECODER gainDec_ = nullptr;
  UNI_DRC_CONFIG config_{};
};

TEST(DrcGainDecoderLifecycleTest, OpenAndCloseInitializeAndClearHandle) {
  HANDLE_DRC_GAIN_DECODER gainDec = nullptr;

  ASSERT_EQ(drcDec_GainDecoder_Open(&gainDec), DE_OK);
  ASSERT_NE(gainDec, nullptr);
  EXPECT_EQ(gainDec->multiBandActiveDrcIndex, -1);
  EXPECT_EQ(gainDec->channelGainActiveDrcIndex, -1);

  ASSERT_EQ(drcDec_GainDecoder_Close(&gainDec), DE_OK);
  EXPECT_EQ(gainDec, nullptr);

  EXPECT_EQ(drcDec_GainDecoder_Close(&gainDec), DE_OK);
}

TEST_F(DrcGainDecoderPublicApiTest,
       SetParamAndInitExposeConfiguredFrameSizeAndDeltaTmin) {
  EXPECT_EQ(drcDec_GainDecoder_SetParam(gainDec_, GAIN_DEC_FRAME_SIZE, -1),
            DE_PARAM_OUT_OF_RANGE);
  EXPECT_EQ(drcDec_GainDecoder_SetParam(gainDec_, GAIN_DEC_SAMPLE_RATE, -1),
            DE_PARAM_OUT_OF_RANGE);
  EXPECT_EQ(drcDec_GainDecoder_SetParam(
                gainDec_, static_cast<GAIN_DEC_PARAM>(99), 1),
            DE_PARAM_INVALID);

  ASSERT_EQ(drcDec_GainDecoder_SetParam(gainDec_, GAIN_DEC_FRAME_SIZE,
                                        kFrameSize),
            DE_OK);
  ASSERT_EQ(drcDec_GainDecoder_SetParam(gainDec_, GAIN_DEC_SAMPLE_RATE, 48000),
            DE_OK);
  ASSERT_EQ(drcDec_GainDecoder_Init(gainDec_), DE_OK);

  EXPECT_EQ(drcDec_GainDecoder_GetFrameSize(nullptr), -1);
  EXPECT_EQ(drcDec_GainDecoder_GetDeltaTminDefault(nullptr), -1);
  EXPECT_EQ(drcDec_GainDecoder_GetFrameSize(gainDec_), kFrameSize);
  EXPECT_EQ(drcDec_GainDecoder_GetDeltaTminDefault(gainDec_),
            getDeltaTmin(48000));
  EXPECT_EQ(gainDec_->drcGainBuffers.lnbPointer, 0);
  EXPECT_EQ(gainDec_->drcGainBuffers.dummyLnb.nNodes[0], 1);
}

TEST_F(DrcGainDecoderPublicApiTest,
       CodecDependentParametersAcceptSupportedModesOnly) {
  EXPECT_EQ(drcDec_GainDecoder_SetCodecDependentParameters(
                gainDec_, static_cast<DELAY_MODE>(7), 1, SDM_QMF64),
            DE_NOT_OK);

  ASSERT_EQ(drcDec_GainDecoder_SetCodecDependentParameters(
                gainDec_, DM_LOW_DELAY, 1, SDM_STFT256),
            DE_OK);
  EXPECT_EQ(gainDec_->delayMode, DM_LOW_DELAY);
  EXPECT_EQ(gainDec_->timeDomainSupported, 1);
  EXPECT_EQ(gainDec_->subbandDomainSupported, SDM_STFT256);
}

TEST_F(DrcGainDecoderPublicApiTest,
       ConfigBuildsMultipleActiveDrcsAndOffsetsFromSelections) {
  ConfigureBasicDecoder();

  config_.drcInstructionsCountInclVirtual = 2;
  config_.drcInstructionsUniDrcCount = 2;
  config_.drcCoefficientsUniDrcCount = 2;

  SetBaseInstruction(&config_.drcInstructionsUniDrc[0], 1, 0,
                     DOWNMIX_ID_BASE_LAYOUT);
  SetBaseInstruction(&config_.drcInstructionsUniDrc[1], 2, 0,
                     DOWNMIX_ID_BASE_LAYOUT);
  SetBaseCoefficient(&config_.drcCoefficientsUniDrc[0], 1);
  SetBaseCoefficient(&config_.drcCoefficientsUniDrc[1], 1);

  const SCHAR selectedDrcSetIds[] = {1, 2};
  const UCHAR selectedDownmixIds[] = {DOWNMIX_ID_BASE_LAYOUT,
                                      DOWNMIX_ID_BASE_LAYOUT};

  ASSERT_EQ(drcDec_GainDecoder_Config(gainDec_, &config_, 2,
                                      selectedDrcSetIds, selectedDownmixIds),
            DE_OK);

  EXPECT_EQ(gainDec_->nActiveDrcs, 2);
  EXPECT_EQ(gainDec_->activeDrc[0].activeDrcOffset, 0);
  EXPECT_EQ(gainDec_->activeDrc[1].activeDrcOffset, 1);
  EXPECT_EQ(gainDec_->activeDrc[0].pInst, &config_.drcInstructionsUniDrc[0]);
  EXPECT_EQ(gainDec_->activeDrc[1].pCoef, &config_.drcCoefficientsUniDrc[1]);
}

TEST_F(DrcGainDecoderPublicApiTest,
       PreprocessWrapsNodeBufferPointerAndResetsPerFrameState) {
  ConfigureBasicDecoder();

  gainDec_->drcGainBuffers.lnbPointer = NUM_LNB_FRAMES - 1;
  gainDec_->activeDrc[0].subbandGainsReady = 1;
  gainDec_->activeDrc[0].lnbIndexForChannel[0][0] = 42;
  gainDec_->drcGainBuffers.channelGain[0][0] = 0;

  ASSERT_EQ(drcDec_GainDecoder_Preprocess(gainDec_, nullptr, 0,
                                          static_cast<FIXP_SGL>(0),
                                          static_cast<FIXP_SGL>(0)),
            DE_OK);

  EXPECT_EQ(gainDec_->drcGainBuffers.lnbPointer, 0);
  EXPECT_EQ(gainDec_->activeDrc[0].subbandGainsReady, 0);
  EXPECT_EQ(gainDec_->activeDrc[0].lnbIndexForChannel[0][0], -1);
  EXPECT_EQ(gainDec_->drcGainBuffers.channelGain[0][0],
            FL2FXCONST_DBL(1.0f / (float)(1 << 8)));
}

TEST_F(DrcGainDecoderPublicApiTest,
       ConcealUsesSelectedSequenceCountAndAttenuatesLatestGain) {
  ConfigureSingleSelectedDrc();

  UNI_DRC_GAIN gain = {};
  gain.nNodes[0] = 2;
  gain.gainNode[0][1].gainDb = FL2FXCONST_SGL(4.0f / (float)(1 << 7));
  gain.nNodes[1] = 2;
  gain.gainNode[1][1].gainDb = FL2FXCONST_SGL(-4.0f / (float)(1 << 7));
  config_.drcCoefficientsUniDrc[0].gainSequenceCount = 2;

  ASSERT_EQ(drcDec_GainDecoder_Conceal(gainDec_, &config_, &gain), DE_OK);

  EXPECT_EQ(gain.nNodes[0], 1);
  EXPECT_EQ(gain.nNodes[1], 1);
  EXPECT_EQ(gain.gainNode[0][0].gainDb,
            FX_DBL2FX_SGL(
                fMult(FL2FXCONST_SGL(0.9f), FL2FXCONST_SGL(4.0f / (float)(1 << 7)))));
  EXPECT_EQ(gain.gainNode[1][0].gainDb,
            FX_DBL2FX_SGL(fMult(FL2FXCONST_SGL(0.98f),
                                FL2FXCONST_SGL(-4.0f / (float)(1 << 7)))));
  EXPECT_EQ(gain.gainNode[0][0].time, kFrameSize - 1);
  EXPECT_EQ(gain.gainNode[1][0].time, kFrameSize - 1);
}

TEST_F(DrcGainDecoderPublicApiTest,
       ConcealFallsBackToSingleSequenceWithoutSelectedCoefficients) {
  ConfigureBasicDecoder();

  UNI_DRC_CONFIG config = {};
  UNI_DRC_GAIN gain = {};
  gain.nNodes[0] = 20;
  gain.gainNode[0][0].gainDb = FL2FXCONST_SGL(1.0f / (float)(1 << 7));
  gain.nNodes[1] = 3;

  ASSERT_EQ(drcDec_GainDecoder_Conceal(gainDec_, &config, &gain), DE_OK);

  EXPECT_EQ(gain.nNodes[0], 1);
  EXPECT_EQ(gain.gainNode[0][0].gainDb, static_cast<FIXP_SGL>(0));
  EXPECT_EQ(gain.gainNode[0][0].time, kFrameSize - 1);
  EXPECT_EQ(gain.nNodes[1], 3);
}

TEST_F(DrcGainDecoderPublicApiTest,
       SetChannelGainsCopiesStartupStateForChannelGainDrc) {
  std::array<FIXP_DBL, 8> channelGainDb = {
      static_cast<FIXP_DBL>(0), static_cast<FIXP_DBL>(MINVAL_DBL)};
  std::array<FIXP_DBL, 8> audioBuffer = {1, 2, 3, 4, 5, 6, 7, 8};
  const auto originalAudio = audioBuffer;

  gainDec_->channelGainActiveDrcIndex = 0;
  gainDec_->status = 0;

  drcDec_GainDecoder_SetChannelGains(gainDec_, 2, 4, channelGainDb.data(), 4,
                                     audioBuffer.data());

  EXPECT_EQ(audioBuffer, originalAudio);
  EXPECT_EQ(gainDec_->status, 1);
  EXPECT_EQ(gainDec_->channelGain[0],
            FL2FXCONST_DBL(1.0f / (float)(1 << 8)));
  EXPECT_EQ(gainDec_->channelGain[1], static_cast<FIXP_DBL>(0));
  EXPECT_EQ(gainDec_->drcGainBuffers.channelGain[0][0], gainDec_->channelGain[0]);
  EXPECT_EQ(gainDec_->drcGainBuffers.channelGain[1][NUM_LNB_FRAMES - 1],
            gainDec_->channelGain[1]);
}

TEST_F(DrcGainDecoderPublicApiTest,
       SetChannelGainsCanMuteOutputWithoutChannelGainDrc) {
  std::array<FIXP_DBL, 8> channelGainDb = {static_cast<FIXP_DBL>(MINVAL_DBL)};
  std::array<FIXP_DBL, 8> audioBuffer = {1, 2, 3, 4, 5, 6, 7, 8};

  gainDec_->channelGainActiveDrcIndex = -1;
  gainDec_->status = 0;

  drcDec_GainDecoder_SetChannelGains(gainDec_, 1, 4, channelGainDb.data(), 4,
                                     audioBuffer.data());

  EXPECT_EQ(audioBuffer[0], static_cast<FIXP_DBL>(0));
  EXPECT_EQ(audioBuffer[1], static_cast<FIXP_DBL>(0));
  EXPECT_EQ(audioBuffer[2], static_cast<FIXP_DBL>(0));
  EXPECT_EQ(audioBuffer[3], static_cast<FIXP_DBL>(0));
}

TEST_F(DrcGainDecoderPublicApiTest,
       ProcessFunctionsRespectSupportFlagsAndSkipUnmatchedLocations) {
  FIXP_DBL timeBuffer[4] = {};
  FIXP_DBL realBuffer[1] = {};
  FIXP_DBL* realPtrs[1] = {realBuffer};
  FIXP_DBL* imagPtrs[1] = {nullptr};
  DRC_INSTRUCTIONS_UNI_DRC instruction = {};

  EXPECT_EQ(drcDec_GainDecoder_ProcessTimeDomain(
                gainDec_, 0, GAIN_DEC_DRC1, 0, 0, 1, 4, timeBuffer),
            DE_NOT_OK);

  EXPECT_EQ(drcDec_GainDecoder_ProcessSubbandDomain(
                gainDec_, 0, GAIN_DEC_DRC1, 0, 0, 1, 0, realPtrs, imagPtrs),
            DE_NOT_OK);

  gainDec_->timeDomainSupported = 1;
  gainDec_->subbandDomainSupported = SDM_QMF64;
  gainDec_->nActiveDrcs = 1;
  gainDec_->activeDrc[0].pInst = &instruction;
  instruction.drcApplyToDownmix = 1;
  instruction.downmixId[0] = DOWNMIX_ID_ANY_DOWNMIX;

  EXPECT_EQ(drcDec_GainDecoder_ProcessTimeDomain(
                gainDec_, 0, GAIN_DEC_DRC1, 0, 0, 1, 4, timeBuffer),
            DE_OK);

  EXPECT_EQ(drcDec_GainDecoder_ProcessSubbandDomain(
                gainDec_, 0, GAIN_DEC_DRC1, 0, 0, 1, 0, realPtrs, imagPtrs),
            DE_OK);
}

TEST_F(DrcGainDecoderPublicApiTest,
       LoudnessNormalizationSetterStoresLatestValue) {
  const FIXP_DBL loudnessGainDb = FL2FXCONST_DBL(3.0f / (float)(1 << 7));

  ASSERT_EQ(drcDec_GainDecoder_SetLoudnessNormalizationGainDb(
                gainDec_, loudnessGainDb),
            DE_OK);
  EXPECT_EQ(gainDec_->loudnessNormalisationGainDb, loudnessGainDb);
}

}  // namespace
