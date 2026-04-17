#include <gtest/gtest.h>

#include "../../libDRCdec/src/drcDec_types.h"
#include "../../libDRCdec/src/drcDec_gainDecoder.h"
#include "../../libDRCdec/src/drcGainDec_init.h"

namespace {

constexpr int kFrameSize = 256;

class DrcGainDecInitTest : public ::testing::Test {
 protected:
  void SetUp() override {
    gainDec_.frameSize = kFrameSize;
    gainDec_.deltaTminDefault = kFrameSize;
    gainDec_.multiBandActiveDrcIndex = -1;
    gainDec_.channelGainActiveDrcIndex = -1;

    config_.drcInstructionsCountInclVirtual = 1;
    config_.drcInstructionsUniDrcCount = 1;
    config_.drcCoefficientsUniDrcCount = 1;

    auto& instruction = config_.drcInstructionsUniDrc[0];
    instruction.drcSetId = 1;
    instruction.drcLocation = LOCATION_SELECTED;
    instruction.drcChannelCount = 2;
    instruction.nDrcChannelGroups = 1;
    instruction.gainSetIndex[0] = 0;
    instruction.gainSetIndex[1] = 0;
    instruction.gainSetIndexForChannelGroup[0] = 0;

    auto& coefficients = config_.drcCoefficientsUniDrc[0];
    coefficients.drcLocation = LOCATION_SELECTED;
    coefficients.gainSetCount = 1;
    coefficients.gainSet[0].bandCount = 1;
  }

  DRC_GAIN_DECODER gainDec_{};
  UNI_DRC_CONFIG config_{};
};

TEST(DrcGainDecInitStandaloneTest, InitGainDecRejectsDeltaTminLargerThanFrameSize) {
  DRC_GAIN_DECODER gainDec{};
  gainDec.frameSize = kFrameSize;
  gainDec.deltaTminDefault = kFrameSize + 1;

  EXPECT_EQ(initGainDec(&gainDec), DE_NOT_OK);
}

TEST(DrcGainDecInitStandaloneTest, InitGainDecInitializesStartupNodesAndUnityGains) {
  DRC_GAIN_DECODER gainDec{};
  gainDec.frameSize = kFrameSize;
  gainDec.deltaTminDefault = kFrameSize;

  ASSERT_EQ(initGainDec(&gainDec), DE_OK);
  EXPECT_EQ(gainDec.activeDrc[0].lnbIndexForChannel[0][0], 0);
  EXPECT_EQ(gainDec.activeDrc[0].lnbIndexForChannel[0][1], -1);
  EXPECT_EQ(gainDec.activeDrc[MAX_ACTIVE_DRCS - 1].lnbIndexForChannel[7][0], 0);
  EXPECT_EQ(gainDec.activeDrc[MAX_ACTIVE_DRCS - 1].lnbIndexForChannel[7][NUM_LNB_FRAMES - 1],
            -1);
  EXPECT_EQ(gainDec.channelGain[0], FL2FXCONST_DBL(1.0f / (float)(1 << 8)));
  EXPECT_EQ(gainDec.channelGain[7], FL2FXCONST_DBL(1.0f / (float)(1 << 8)));
  EXPECT_EQ(gainDec.dummySubbandGains[0], FL2FXCONST_DBL(1.0f / (float)(1 << 7)));
  EXPECT_EQ(gainDec.dummySubbandGains[(4 * 1024 / 256) - 1],
            FL2FXCONST_DBL(1.0f / (float)(1 << 7)));
  EXPECT_EQ(gainDec.status, 0);
}

TEST(DrcGainDecInitStandaloneTest, InitDrcGainBuffersInitializesNodeBuffersAndDelayLines) {
  DRC_GAIN_BUFFERS gainBuffers{};

  initDrcGainBuffers(kFrameSize, &gainBuffers);

  EXPECT_EQ(gainBuffers.linearNodeBuffer[0].nNodes[0], 1);
  EXPECT_EQ(gainBuffers.linearNodeBuffer[0].linearNode[0][0].gainLin,
            FL2FXCONST_DBL(1.0f / (float)(1 << 7)));
  EXPECT_EQ(gainBuffers.linearNodeBuffer[0].linearNode[0][0].time, 0);
  EXPECT_EQ(gainBuffers.linearNodeBuffer[11].linearNode[NUM_LNB_FRAMES - 1][0].time,
            kFrameSize - 1);
  EXPECT_EQ(gainBuffers.dummyLnb.gainInterpolationType, GIT_LINEAR);
  EXPECT_EQ(gainBuffers.dummyLnb.nNodes[0], 1);
  EXPECT_EQ(gainBuffers.dummyLnb.linearNode[0][0].time, kFrameSize - 1);
  EXPECT_EQ(gainBuffers.channelGain[0][0], FL2FXCONST_DBL(1.0f / (float)(1 << 8)));
  EXPECT_EQ(gainBuffers.channelGain[7][NUM_LNB_FRAMES - 1],
            FL2FXCONST_DBL(1.0f / (float)(1 << 8)));
  EXPECT_EQ(gainBuffers.lnbPointer, 0);
}

TEST_F(DrcGainDecInitTest, InitActiveDrcRejectsUnknownInstructionId) {
  config_.drcInstructionsCountInclVirtual = 0;

  EXPECT_EQ(initActiveDrc(&gainDec_, &config_, 7, DOWNMIX_ID_BASE_LAYOUT), DE_NOT_OK);
}

TEST_F(DrcGainDecInitTest, InitActiveDrcRejectsMissingCoefficients) {
  config_.drcCoefficientsUniDrcCount = 0;

  EXPECT_EQ(initActiveDrc(&gainDec_, &config_, 1, DOWNMIX_ID_BASE_LAYOUT), DE_NOT_OK);
}

TEST_F(DrcGainDecInitTest, InitActiveDrcRejectsMismatchedFrameSize) {
  auto& coefficients = config_.drcCoefficientsUniDrc[0];
  coefficients.drcFrameSizePresent = 1;
  coefficients.drcFrameSize = kFrameSize + 1;

  EXPECT_EQ(initActiveDrc(&gainDec_, &config_, 1, DOWNMIX_ID_BASE_LAYOUT), DE_NOT_OK);
}

TEST_F(DrcGainDecInitTest, InitActiveDrcRejectsDerivedChannelGroupCountMismatch) {
  auto& instruction = config_.drcInstructionsUniDrc[0];
  instruction.gainSetIndex[1] = 1;
  instruction.nDrcChannelGroups = 1;
  config_.drcCoefficientsUniDrc[0].gainSetCount = 2;
  config_.drcCoefficientsUniDrc[0].gainSet[1].bandCount = 1;

  EXPECT_EQ(initActiveDrc(&gainDec_, &config_, 1, DOWNMIX_ID_BASE_LAYOUT), DE_NOT_OK);
}

TEST_F(DrcGainDecInitTest, InitActiveDrcRejectsDerivedChannelGroupIndexMismatch) {
  auto& instruction = config_.drcInstructionsUniDrc[0];
  instruction.gainSetIndex[1] = 1;
  instruction.nDrcChannelGroups = 2;
  instruction.gainSetIndexForChannelGroup[1] = 0;
  config_.drcCoefficientsUniDrc[0].gainSetCount = 2;
  config_.drcCoefficientsUniDrc[0].gainSet[1].bandCount = 1;

  EXPECT_EQ(initActiveDrc(&gainDec_, &config_, 1, DOWNMIX_ID_BASE_LAYOUT), DE_NOT_OK);
}

TEST_F(DrcGainDecInitTest, InitActiveDrcInitializesSingleBandActiveDrc) {
  ASSERT_EQ(initActiveDrc(&gainDec_, &config_, 1, DOWNMIX_ID_BASE_LAYOUT), DE_OK);

  EXPECT_EQ(gainDec_.nActiveDrcs, 1);
  EXPECT_EQ(gainDec_.channelGainActiveDrcIndex, 0);
  EXPECT_EQ(gainDec_.multiBandActiveDrcIndex, -1);
  EXPECT_EQ(gainDec_.activeDrc[0].pInst, &config_.drcInstructionsUniDrc[0]);
  EXPECT_EQ(gainDec_.activeDrc[0].pCoef, &config_.drcCoefficientsUniDrc[0]);
  EXPECT_EQ(gainDec_.activeDrc[0].channelGroupIsParametricDrc[0], 0);
  EXPECT_EQ(gainDec_.activeDrc[0].bandCountForChannelGroup[0], 1);
  EXPECT_EQ(gainDec_.activeDrc[0].gainElementCount, 1);
  EXPECT_EQ(gainDec_.activeDrc[0].gainElementForGroup[0], 0);
}

TEST_F(DrcGainDecInitTest, InitActiveDrcLeavesChannelGainIndexUnsetForNonBaseDownmix) {
  ASSERT_EQ(initActiveDrc(&gainDec_, &config_, 1, 7), DE_OK);

  EXPECT_EQ(gainDec_.channelGainActiveDrcIndex, -1);
}

TEST_F(DrcGainDecInitTest, InitActiveDrcMarksOutOfRangeGainSetAsParametric) {
  auto& instruction = config_.drcInstructionsUniDrc[0];
  instruction.drcChannelCount = 1;
  instruction.gainSetIndex[0] = 1;
  instruction.nDrcChannelGroups = 1;
  instruction.gainSetIndexForChannelGroup[0] = 1;

  ASSERT_EQ(initActiveDrc(&gainDec_, &config_, 1, DOWNMIX_ID_BASE_LAYOUT), DE_OK);

  EXPECT_EQ(gainDec_.activeDrc[0].channelGroupIsParametricDrc[0], 1);
  EXPECT_EQ(gainDec_.activeDrc[0].bandCountForChannelGroup[0], 1);
  EXPECT_EQ(gainDec_.activeDrc[0].gainElementCount, 1);
}

TEST_F(DrcGainDecInitTest, InitActiveDrcInitializesDuckingGroupsWithSingleBandElements) {
  auto& instruction = config_.drcInstructionsUniDrc[0];
  instruction.drcSetEffect = EB_DUCK_OTHER;
  instruction.gainSetIndex[0] = -1;
  instruction.gainSetIndex[1] = 0;
  instruction.duckingModificationForChannel[0].duckingScaling =
      FL2FXCONST_SGL(0.5f / (float)(1 << 2));
  instruction.duckingModificationForChannel[1].duckingScaling =
      FL2FXCONST_SGL(1.0f / (float)(1 << 2));

  ASSERT_EQ(initActiveDrc(&gainDec_, &config_, 1, DOWNMIX_ID_BASE_LAYOUT), DE_OK);

  EXPECT_EQ(gainDec_.activeDrc[0].channelGroupForChannel[0], 0);
  EXPECT_EQ(gainDec_.activeDrc[0].channelGroupForChannel[1], -1);
  EXPECT_EQ(gainDec_.activeDrc[0].duckingModificationForChannelGroup[0].duckingScalingPresent, 1);
  EXPECT_EQ(gainDec_.activeDrc[0].bandCountForChannelGroup[0], 1);
  EXPECT_EQ(gainDec_.activeDrc[0].gainElementCount, 1);
}

TEST_F(DrcGainDecInitTest, InitActiveDrcTracksMultibandSelection) {
  config_.drcCoefficientsUniDrc[0].gainSet[0].bandCount = 2;

  ASSERT_EQ(initActiveDrc(&gainDec_, &config_, 1, DOWNMIX_ID_BASE_LAYOUT), DE_OK);

  EXPECT_EQ(gainDec_.multiBandActiveDrcIndex, 0);
  EXPECT_EQ(gainDec_.channelGainActiveDrcIndex, 0);
  EXPECT_EQ(gainDec_.activeDrc[0].bandCountForChannelGroup[0], 2);
  EXPECT_EQ(gainDec_.activeDrc[0].gainElementCount, 2);
}

TEST_F(DrcGainDecInitTest, InitActiveDrcRejectsSecondMultibandSelection) {
  gainDec_.multiBandActiveDrcIndex = 0;
  config_.drcCoefficientsUniDrc[0].gainSet[0].bandCount = 2;

  EXPECT_EQ(initActiveDrc(&gainDec_, &config_, 1, DOWNMIX_ID_BASE_LAYOUT), DE_NOT_OK);
}

TEST_F(DrcGainDecInitTest, InitActiveDrcAllowsVirtualInstructionsWithoutCoefficients) {
  auto& instruction = config_.drcInstructionsUniDrc[0];
  instruction.drcSetId = -2;
  instruction.nDrcChannelGroups = 0;
  config_.drcInstructionsUniDrcCount = 0;
  config_.drcCoefficientsUniDrcCount = 0;

  ASSERT_EQ(initActiveDrc(&gainDec_, &config_, -2, DOWNMIX_ID_BASE_LAYOUT), DE_OK);

  EXPECT_EQ(gainDec_.nActiveDrcs, 1);
  EXPECT_EQ(gainDec_.activeDrc[0].pInst, &config_.drcInstructionsUniDrc[0]);
  EXPECT_EQ(gainDec_.activeDrc[0].pCoef, nullptr);
  EXPECT_EQ(gainDec_.channelGainActiveDrcIndex, -1);
}

TEST(DrcGainDecInitOffsetTest, InitActiveDrcOffsetAccumulatesGainElementOffsets) {
  DRC_GAIN_DECODER gainDec{};
  gainDec.nActiveDrcs = 3;
  gainDec.activeDrc[0].gainElementCount = 2;
  gainDec.activeDrc[1].gainElementCount = 3;
  gainDec.activeDrc[2].gainElementCount = 1;

  ASSERT_EQ(initActiveDrcOffset(&gainDec), DE_OK);
  EXPECT_EQ(gainDec.activeDrc[0].activeDrcOffset, 0);
  EXPECT_EQ(gainDec.activeDrc[1].activeDrcOffset, 2);
  EXPECT_EQ(gainDec.activeDrc[2].activeDrcOffset, 5);
}

TEST(DrcGainDecInitOffsetTest, InitActiveDrcOffsetRejectsMoreThanTwelveGainElements) {
  DRC_GAIN_DECODER gainDec{};
  gainDec.nActiveDrcs = 2;
  gainDec.activeDrc[0].gainElementCount = 10;
  gainDec.activeDrc[1].gainElementCount = 3;

  EXPECT_EQ(initActiveDrcOffset(&gainDec), DE_NOT_OK);
  EXPECT_EQ(gainDec.activeDrc[0].activeDrcOffset, 0);
  EXPECT_EQ(gainDec.activeDrc[1].activeDrcOffset, 10);
  EXPECT_EQ(gainDec.nActiveDrcs, 1);
}

}  // namespace
