#include <array>

#include <gtest/gtest.h>

#include "aacdecoder.h"
#include "aacdecoder_lib.h"

namespace {

class CoreAacDecoderTest : public ::testing::Test {
 protected:
  void SetUp() override { decoder_ = CAacDecoder_Open(TT_MP4_RAW); }

  void TearDown() override { CAacDecoder_Close(decoder_); }

  HANDLE_AACDECODER decoder_ = nullptr;
};

class PublicAacDecoderTest : public ::testing::Test {
 protected:
  void SetUp() override { decoder_ = aacDecoder_Open(TT_MP4_RAW, 2); }

  void TearDown() override { aacDecoder_Close(decoder_); }

  HANDLE_AACDECODER decoder_ = nullptr;
};

TEST(AacDecoderAncDataInitTest, RejectsNegativeBufferSize) {
  CAncData ancData = {};
  std::array<UCHAR, 4> buffer = {};

  const AAC_DECODER_ERROR result =
      CAacDecoder_AncDataInit(&ancData, buffer.data(), -1);

  EXPECT_EQ(result, AAC_DEC_ANC_DATA_ERROR);
}

TEST(AacDecoderAncDataInitTest, ResetsOffsetsAndElementCount) {
  CAncData ancData = {};
  std::array<UCHAR, 4> buffer = {};
  ancData.nrElements = 3;
  ancData.offset[0] = 1;
  ancData.offset[1] = 2;
  ancData.offset[2] = 3;

  const AAC_DECODER_ERROR result =
      CAacDecoder_AncDataInit(&ancData, buffer.data(), buffer.size());

  EXPECT_EQ(result, AAC_DEC_OK);
  EXPECT_EQ(ancData.buffer, buffer.data());
  EXPECT_EQ(ancData.bufferSize, static_cast<int>(buffer.size()));
  EXPECT_EQ(ancData.nrElements, 0);
  for (int offset : ancData.offset) {
    EXPECT_EQ(offset, 0);
  }
}

TEST(AacDecoderAncDataGetTest, ReturnsRequestedElementSpan) {
  CAncData ancData = {};
  std::array<UCHAR, 6> buffer = {1, 2, 3, 4, 5, 6};
  ancData.buffer = buffer.data();
  ancData.bufferSize = buffer.size();
  ancData.nrElements = 2;
  ancData.offset[0] = 1;
  ancData.offset[1] = 4;
  ancData.offset[2] = 6;
  UCHAR *ptr = reinterpret_cast<UCHAR *>(0x1);
  int size = -1;

  const AAC_DECODER_ERROR result =
      CAacDecoder_AncDataGet(&ancData, 1, &ptr, &size);

  EXPECT_EQ(result, AAC_DEC_OK);
  EXPECT_EQ(ptr, buffer.data() + 4);
  EXPECT_EQ(size, 2);
}

TEST(AacDecoderAncDataGetTest, ReturnsNullForOutOfRangeIndex) {
  CAncData ancData = {};
  std::array<UCHAR, 4> buffer = {1, 2, 3, 4};
  ancData.buffer = buffer.data();
  ancData.bufferSize = buffer.size();
  ancData.nrElements = 1;
  ancData.offset[0] = 0;
  ancData.offset[1] = 4;
  UCHAR *ptr = reinterpret_cast<UCHAR *>(0x1);
  int size = -1;

  const AAC_DECODER_ERROR result =
      CAacDecoder_AncDataGet(&ancData, 1, &ptr, &size);

  EXPECT_EQ(result, AAC_DEC_OK);
  EXPECT_EQ(ptr, nullptr);
  EXPECT_EQ(size, 0);
}

TEST_F(CoreAacDecoderTest, OpenInitializesAncDataAndStreamInfoStorage) {
  ASSERT_NE(decoder_, nullptr);

  EXPECT_EQ(decoder_->ancData.buffer, nullptr);
  EXPECT_EQ(decoder_->ancData.bufferSize, 0);
  EXPECT_EQ(decoder_->ancData.nrElements, 0);
  EXPECT_EQ(decoder_->streamInfo.pChannelIndices, decoder_->channelIndices);
  EXPECT_EQ(decoder_->streamInfo.pChannelType, decoder_->channelType);
  EXPECT_EQ(decoder_->downscaleFactor, 1);
  EXPECT_EQ(decoder_->downscaleFactorInBS, 1);
}

TEST(AacDecoderGetStreamInfoTest, ReturnsNullForNullHandle) {
  EXPECT_EQ(CAacDecoder_GetStreamInfo(nullptr), nullptr);
}

TEST_F(CoreAacDecoderTest, CtrlCfgChangeStoresFlushAndBuildUpState) {
  ASSERT_NE(decoder_, nullptr);

  const AAC_DECODER_ERROR result =
      CAacDecoder_CtrlCFGChange(decoder_, 3, -2, 4, -1);

  EXPECT_EQ(result, AAC_DEC_OK);
  EXPECT_EQ(decoder_->flushStatus, 3);
  EXPECT_EQ(decoder_->flushCnt, -2);
  EXPECT_EQ(decoder_->buildUpStatus, 4);
  EXPECT_EQ(decoder_->buildUpCnt, -1);
}

TEST_F(CoreAacDecoderTest, InitRejectsUnsupportedAot) {
  ASSERT_NE(decoder_, nullptr);
  CSAudioSpecificConfig asc = {};
  UCHAR configChanged = 0;
  asc.m_aot = AOT_NULL_OBJECT;

  const AAC_DECODER_ERROR result =
      CAacDecoder_Init(decoder_, &asc, 0, &configChanged);

  EXPECT_EQ(result, AAC_DEC_UNSUPPORTED_AOT);
}

TEST_F(CoreAacDecoderTest, InitRejectsScalableExtensionLayering) {
  ASSERT_NE(decoder_, nullptr);
  CSAudioSpecificConfig asc = {};
  UCHAR configChanged = 0;
  asc.m_aot = AOT_ER_AAC_SCAL;
  asc.m_sc.m_gaSpecificConfig.m_layer = 1;

  const AAC_DECODER_ERROR result =
      CAacDecoder_Init(decoder_, &asc, 0, &configChanged);

  EXPECT_EQ(result, AAC_DEC_UNSUPPORTED_FORMAT);
}

TEST(AacDecoderCloseTest, AcceptsNullHandle) {
  EXPECT_NO_FATAL_FAILURE(CAacDecoder_Close(nullptr));
}

TEST_F(CoreAacDecoderTest, SignalInterruptionHandlesUsacWithoutChannels) {
  ASSERT_NE(decoder_, nullptr);
  decoder_->flags[0] = AC_USAC;
  decoder_->aacChannels = 0;

  EXPECT_NO_FATAL_FAILURE(CAacDecoder_SignalInterruption(decoder_));
}

TEST_F(PublicAacDecoderTest, OpenCapsLayerCountToSingleLayer) {
  ASSERT_NE(decoder_, nullptr);

  EXPECT_EQ(decoder_->nrOfLayers, 1);
}

TEST_F(PublicAacDecoderTest, GetStreamInfoReturnsDecoderStorage) {
  ASSERT_NE(decoder_, nullptr);

  EXPECT_EQ(aacDecoder_GetStreamInfo(decoder_), &decoder_->streamInfo);
}

TEST_F(PublicAacDecoderTest, SyncQmfModeUsesHqForUsacStreams) {
  ASSERT_NE(decoder_, nullptr);
  decoder_->qmfModeUser = NOT_DEFINED;
  decoder_->streamInfo.aot = AOT_USAC;
  decoder_->streamInfo.aacNumChannels = 2;
  decoder_->flags[0] = 0;
  decoder_->mpsEnableCurr = 0;

  CAacDecoder_SyncQmfMode(decoder_);

  EXPECT_EQ(decoder_->qmfModeCurr, MODE_HQ);
  EXPECT_FALSE(decoder_->psPossible);
}

TEST_F(PublicAacDecoderTest, SyncQmfModeUsesLpWhenNoSpecialModeIsNeeded) {
  ASSERT_NE(decoder_, nullptr);
  decoder_->qmfModeUser = NOT_DEFINED;
  decoder_->streamInfo.aot = AOT_AAC_LC;
  decoder_->streamInfo.aacNumChannels = 2;
  decoder_->flags[0] = 0;
  decoder_->mpsEnableCurr = 0;

  CAacDecoder_SyncQmfMode(decoder_);

  EXPECT_EQ(decoder_->qmfModeCurr, MODE_LP);
  EXPECT_FALSE(decoder_->psPossible);
}

TEST_F(PublicAacDecoderTest, SyncQmfModeKeepsPsPossibleForSingleChannelPsStream) {
  ASSERT_NE(decoder_, nullptr);
  decoder_->qmfModeUser = NOT_DEFINED;
  decoder_->streamInfo.aot = AOT_PS;
  decoder_->streamInfo.aacNumChannels = 1;
  decoder_->flags[0] = 0;
  decoder_->mpsEnableCurr = 0;

  CAacDecoder_SyncQmfMode(decoder_);

  EXPECT_EQ(decoder_->qmfModeCurr, MODE_HQ);
  EXPECT_TRUE(decoder_->psPossible);
}

TEST_F(PublicAacDecoderTest, SyncQmfModeOverridesLowDelayMpsLowPowerRequest) {
  ASSERT_NE(decoder_, nullptr);
  decoder_->qmfModeUser = MODE_LP;
  decoder_->streamInfo.aot = AOT_ER_AAC_LD;
  decoder_->streamInfo.aacNumChannels = 2;
  decoder_->flags[0] = AC_MPS_PRESENT;
  decoder_->mpsEnableCurr = 1;

  CAacDecoder_SyncQmfMode(decoder_);

  EXPECT_EQ(decoder_->qmfModeCurr, MODE_HQ);
}

}  // namespace
