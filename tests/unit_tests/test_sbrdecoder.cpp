#include <array>

#include <gtest/gtest.h>

#define sbrDecoder_Open sbrDecoder_Open_for_test
#define sbrDecoder_InitElement sbrDecoder_InitElement_for_test
#define sbrDecoder_FreeMem sbrDecoder_FreeMem_for_test
#define sbrDecoder_Header sbrDecoder_Header_for_test
#define sbrDecoder_SetParam sbrDecoder_SetParam_for_test
#define sbrDecoder_drcFeedChannel sbrDecoder_drcFeedChannel_for_test
#define sbrDecoder_drcDisable sbrDecoder_drcDisable_for_test
#define sbrDecoder_Parse sbrDecoder_Parse_for_test
#define sbrDecoder_Apply sbrDecoder_Apply_for_test
#define sbrDecoder_Close sbrDecoder_Close_for_test
#define sbrDecoder_GetLibInfo sbrDecoder_GetLibInfo_for_test
#define sbrDecoder_GetDelay sbrDecoder_GetDelay_for_test
#include "../../libSBRdec/src/sbrdecoder.cpp"
#undef sbrDecoder_Open
#undef sbrDecoder_InitElement
#undef sbrDecoder_FreeMem
#undef sbrDecoder_Header
#undef sbrDecoder_SetParam
#undef sbrDecoder_drcFeedChannel
#undef sbrDecoder_drcDisable
#undef sbrDecoder_Parse
#undef sbrDecoder_Apply
#undef sbrDecoder_Close
#undef sbrDecoder_GetLibInfo
#undef sbrDecoder_GetDelay

namespace {

TEST(SbrDecoderHelpersTest, SetFrameErrorFlagUpdatesSelectedOrAllSlots) {
  SBR_DECODER_ELEMENT element = {};
  element.useFrameSlot = 1;

  setFrameErrorFlag(nullptr, FRAME_ERROR);
  setFrameErrorFlag(&element, 7);

  EXPECT_EQ(element.frameErrorFlag[0], 0);
  EXPECT_EQ(element.frameErrorFlag[1], 7);

  setFrameErrorFlag(&element, FRAME_ERROR_ALLSLOTS);

  EXPECT_EQ(element.frameErrorFlag[0], FRAME_ERROR);
  EXPECT_EQ(element.frameErrorFlag[1], FRAME_ERROR);
}

TEST(SbrDecoderHelpersTest, HeaderSlotSelectsFreeSlotWhenCurrentIsOccupied) {
  UCHAR uniqueSlots[(1) + 1] = {0, 1};
  UCHAR sharedSlots[(1) + 1] = {1, 1};

  EXPECT_EQ(getHeaderSlot(0, uniqueSlots), 0);
  EXPECT_EQ(getHeaderSlot(0, sharedSlots), 0);
}

TEST(SbrDecoderHelpersTest, CopyAndCompareHeaderDataIncludesPointerFixup) {
  SBR_HEADER_DATA source = {};
  SBR_HEADER_DATA dest = {};

  source.syncState = SBR_HEADER;
  source.status = SBRDEC_HDR_STAT_UPDATE;
  source.numberTimeSlots = 16;
  source.numberOfAnalysisBands = 32;
  source.freqBandData.freqBandTableLo[0] = 5;
  source.freqBandData.freqBandTableHi[0] = 10;
  source.freqBandData.freqBandTableNoise[0] = 2;
  source.freqBandData.v_k_master[0] = 3;

  copySbrHeader(&dest, &source);

  EXPECT_EQ(compareSbrHeader(&source, &dest), 0);
  EXPECT_EQ(dest.freqBandData.freqBandTable[0],
            dest.freqBandData.freqBandTableLo);
  EXPECT_EQ(dest.freqBandData.freqBandTable[1],
            dest.freqBandData.freqBandTableHi);

  dest.numberTimeSlots += 1;
  EXPECT_NE(compareSbrHeader(&source, &dest), 0);
}

TEST(SbrDecoderLifecycleTest, OpenCloseAndLibInfoValidateArguments) {
  FDK_QMF_DOMAIN qmfDomain = {};
  HANDLE_SBRDECODER handle = nullptr;

  EXPECT_EQ(sbrDecoder_Open_for_test(nullptr, &qmfDomain),
            SBRDEC_INVALID_ARGUMENT);
  EXPECT_EQ(sbrDecoder_Open_for_test(&handle, nullptr), SBRDEC_INVALID_ARGUMENT);
  ASSERT_EQ(sbrDecoder_Open_for_test(&handle, &qmfDomain), SBRDEC_OK);
  ASSERT_NE(handle, nullptr);
  EXPECT_EQ(handle->numDelayFrames, 1);
  EXPECT_EQ(handle->sbrHeader[0][0].syncState, SBR_NOT_INITIALIZED);

  std::array<LIB_INFO, FDK_MODULE_LAST> info = {};
  EXPECT_EQ(sbrDecoder_GetLibInfo_for_test(nullptr), -1);
  EXPECT_EQ(sbrDecoder_GetLibInfo_for_test(info.data()), 0);
  EXPECT_EQ(info[0].module_id, FDK_SBRDEC);
  EXPECT_NE(info[0].flags & CAPF_SBR_HQ, 0u);

  for (auto& entry : info) {
    entry.module_id = FDK_SBRDEC;
  }
  EXPECT_EQ(sbrDecoder_GetLibInfo_for_test(info.data()), -1);

  EXPECT_EQ(sbrDecoder_Close_for_test(&handle), SBRDEC_OK);
  EXPECT_EQ(handle, nullptr);
  EXPECT_EQ(sbrDecoder_Close_for_test(&handle), SBRDEC_OK);
}

TEST(SbrDecoderInitTest, DetectConfigChangeAvoidsAllocationAndValidatesInputs) {
  FDK_QMF_DOMAIN qmfDomain = {};
  HANDLE_SBRDECODER handle = nullptr;
  ASSERT_EQ(sbrDecoder_Open_for_test(&handle, &qmfDomain), SBRDEC_OK);

  UCHAR configChanged = 0;
  EXPECT_EQ(sbrDecoder_InitElement_for_test(
                nullptr, 24000, 48000, 1024, AOT_AAC_LC, ID_SCE, 0, 0, 0,
                AC_CM_DET_CFG_CHANGE, &configChanged, 1),
            SBRDEC_INVALID_ARGUMENT);

  EXPECT_EQ(sbrDecoder_InitElement_for_test(
                handle, 24000, 48000, 1024, AOT_NULL_OBJECT, ID_SCE, 0, 0, 0,
                AC_CM_DET_CFG_CHANGE, &configChanged, 1),
            SBRDEC_UNSUPPORTED_CONFIG);
  EXPECT_EQ(sbrDecoder_InitElement_for_test(
                handle, 24000, 48000, 1024, AOT_AAC_LC, ID_NONE, 0, 0, 0,
                AC_CM_DET_CFG_CHANGE, &configChanged, 1),
            SBRDEC_UNSUPPORTED_CONFIG);

  EXPECT_EQ(sbrDecoder_InitElement_for_test(
                handle, 12000, 48000, 1024, AOT_USAC, ID_SCE, 0, 1, 0,
                AC_CM_DET_CFG_CHANGE, &configChanged, 2),
            SBRDEC_OK);
  EXPECT_EQ(configChanged, 1);
  EXPECT_NE(handle->flags & SBRDEC_SYNTAX_USAC, 0u);
  EXPECT_NE(handle->flags & SBRDEC_QUAD_RATE, 0u);
  EXPECT_NE(handle->flags & SBRDEC_USAC_HARMONICSBR, 0u);
  EXPECT_NE(handle->flags & SBRDEC_ELD_DOWNSCALE, 0u);
  EXPECT_EQ(handle->numSbrElements, 0);

  EXPECT_EQ(sbrDecoder_Close_for_test(&handle), SBRDEC_OK);
}

TEST(SbrDecoderParamTest, SetParamCoversValidationAndFlagToggles) {
  SBR_DECODER_INSTANCE self = {};
  SBR_DECODER_ELEMENT element = {};
  self.pSbrElement[0] = &element;
  self.numSbrElements = 1;
  element.useFrameSlot = 0;
  element.useHeaderSlot[0] = 0;
  self.sbrHeader[0][1].syncState = SBR_HEADER;

  EXPECT_EQ(sbrDecoder_SetParam_for_test(nullptr, SBR_QMF_MODE, 1),
            SBRDEC_NOT_INITIALIZED);
  EXPECT_EQ(sbrDecoder_SetParam_for_test(&self, SBR_SYSTEM_BITSTREAM_DELAY, 2),
            SBRDEC_SET_PARAM_FAIL);

  EXPECT_EQ(sbrDecoder_SetParam_for_test(&self, SBR_SYSTEM_BITSTREAM_DELAY, 0),
            SBRDEC_OK);
  EXPECT_EQ(self.numDelayFrames, 0);

  EXPECT_EQ(sbrDecoder_SetParam_for_test(&self, SBR_QMF_MODE, 1), SBRDEC_OK);
  EXPECT_NE(self.flags & SBRDEC_LOW_POWER, 0u);
  EXPECT_EQ(sbrDecoder_SetParam_for_test(&self, SBR_QMF_MODE, 0), SBRDEC_OK);
  EXPECT_EQ(self.flags & SBRDEC_LOW_POWER, 0u);

  EXPECT_EQ(sbrDecoder_SetParam_for_test(&self, SBR_LD_QMF_TIME_ALIGN, 1),
            SBRDEC_OK);
  EXPECT_NE(self.flags & SBRDEC_LD_MPS_QMF, 0u);
  EXPECT_EQ(sbrDecoder_SetParam_for_test(&self, SBR_LD_QMF_TIME_ALIGN, 0),
            SBRDEC_OK);
  EXPECT_EQ(self.flags & SBRDEC_LD_MPS_QMF, 0u);

  EXPECT_EQ(sbrDecoder_SetParam_for_test(&self, SBR_FLUSH_DATA, 1), SBRDEC_OK);
  EXPECT_NE(self.flags & SBRDEC_FLUSH, 0u);
  EXPECT_EQ(sbrDecoder_SetParam_for_test(&self, SBR_CLEAR_HISTORY, 1),
            SBRDEC_OK);
  EXPECT_NE(self.flags & SBRDEC_FORCE_RESET, 0u);

  EXPECT_EQ(sbrDecoder_SetParam_for_test(&self, SBR_SKIP_QMF, 1), SBRDEC_OK);
  EXPECT_NE(self.flags & SBRDEC_SKIP_QMF_ANA, 0u);
  EXPECT_EQ(self.flags & SBRDEC_SKIP_QMF_SYN, 0u);
  EXPECT_EQ(sbrDecoder_SetParam_for_test(&self, SBR_SKIP_QMF, 2), SBRDEC_OK);
  EXPECT_EQ(self.flags & SBRDEC_SKIP_QMF_ANA, 0u);
  EXPECT_NE(self.flags & SBRDEC_SKIP_QMF_SYN, 0u);

  EXPECT_EQ(sbrDecoder_SetParam_for_test(&self, SBR_BS_INTERRUPTION, 0),
            SBRDEC_OK);
  EXPECT_EQ(self.sbrHeader[0][1].syncState, UPSAMPLING);
  EXPECT_NE(self.sbrHeader[0][1].status & SBRDEC_HDR_STAT_UPDATE, 0);

  EXPECT_EQ(sbrDecoder_SetParam_for_test(&self, static_cast<SBRDEC_PARAM>(99), 0),
            SBRDEC_SET_PARAM_FAIL);
}

TEST(SbrDecoderDrcTest, FeedChannelValidatesInputsAndStoresNonUnityGains) {
  SBR_DECODER_INSTANCE self = {};
  SBR_DECODER_ELEMENT element = {};
  SBR_CHANNEL channel = {};
  self.pSbrElement[0] = &element;
  self.numSbrElements = 1;
  self.numSbrChannels = 1;
  element.elementID = ID_SCE;
  element.nChannels = 1;
  element.pSbrChannel[0] = &channel;

  std::array<FIXP_DBL, 2> factors = {FL2FXCONST_DBL(0.5), (FIXP_DBL)0};
  std::array<USHORT, 2> bandTop = {4, 8};

  EXPECT_EQ(sbrDecoder_drcFeedChannel_for_test(nullptr, 0, factors.size(),
                                               factors.data(), 1, 0, 0,
                                               bandTop.data()),
            SBRDEC_NOT_INITIALIZED);
  EXPECT_EQ(sbrDecoder_drcFeedChannel_for_test(&self, 9, factors.size(),
                                               factors.data(), 1, 0, 0,
                                               bandTop.data()),
            SBRDEC_SET_PARAM_FAIL);
  EXPECT_EQ(sbrDecoder_drcFeedChannel_for_test(&self, 0, factors.size(), nullptr,
                                               1, 0, 0, bandTop.data()),
            SBRDEC_SET_PARAM_FAIL);

  EXPECT_EQ(sbrDecoder_drcFeedChannel_for_test(&self, 0, factors.size(),
                                               factors.data(), 1, 3, 2,
                                               bandTop.data()),
            SBRDEC_OK);
  EXPECT_EQ(channel.SbrDec.sbrDrcChannel.enable, 1);
  EXPECT_EQ(channel.SbrDec.sbrDrcChannel.numBandsNext, factors.size());
  EXPECT_EQ(channel.SbrDec.sbrDrcChannel.bandTopNext[1], 8);
  EXPECT_EQ(channel.SbrDec.sbrDrcChannel.winSequenceNext, 2);
  EXPECT_EQ(channel.SbrDec.sbrDrcChannel.drcInterpolationSchemeNext, 3);

  sbrDecoder_drcDisable_for_test(&self, 0);
  EXPECT_EQ(channel.SbrDec.sbrDrcChannel.enable, 0);
}

TEST(SbrDecoderDelayTest, GetDelayCoversGaLdAndSkippedSynthesisPaths) {
  SBR_DECODER_INSTANCE self = {};
  self.numSbrElements = 1;
  self.numSbrChannels = 1;

  EXPECT_EQ(sbrDecoder_GetDelay_for_test(nullptr), 0u);

  self.coreCodec = AOT_AAC_LC;
  self.flags = 0;
  EXPECT_EQ(sbrDecoder_GetDelay_for_test(&self), 962u);

  self.flags = SBRDEC_SKIP_QMF_SYN;
  EXPECT_EQ(sbrDecoder_GetDelay_for_test(&self), 705u);

  self.flags = SBRDEC_DOWNSAMPLE;
  EXPECT_EQ(sbrDecoder_GetDelay_for_test(&self), 481u);

  self.coreCodec = AOT_ER_AAC_ELD;
  self.flags = SBRDEC_ELD_GRID;
  EXPECT_EQ(sbrDecoder_GetDelay_for_test(&self), 64u);

  self.flags = SBRDEC_ELD_GRID | SBRDEC_DOWNSAMPLE | SBRDEC_LD_MPS_QMF;
  EXPECT_EQ(sbrDecoder_GetDelay_for_test(&self), 64u);

  self.coreCodec = AOT_USAC;
  self.flags = 0;
  EXPECT_EQ(sbrDecoder_GetDelay_for_test(&self), 0u);
}

}  // namespace
