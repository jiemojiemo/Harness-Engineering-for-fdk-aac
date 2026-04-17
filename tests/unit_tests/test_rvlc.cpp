#include <array>
#include <initializer_list>
#include <utility>

#include <gtest/gtest.h>

#include "rvlc.h"

namespace {

FDK_BITSTREAM MakeReader(
    std::array<UCHAR, 16> *buffer,
    std::initializer_list<std::pair<UINT, UINT>> bitFields) {
  FDK_BITSTREAM writer;
  FDKinitBitStream(&writer, buffer->data(), buffer->size(), 0, BS_WRITER);
  for (const auto &field : bitFields) {
    FDKwriteBits(&writer, field.first, field.second);
  }

  FDK_BITSTREAM reader;
  FDKinitBitStream(&reader, buffer->data(), buffer->size(),
                   FDKgetValidBits(&writer), BS_READER);
  return reader;
}

void AttachDynamicAndCommonData(CAacDecoderChannelInfo *channelInfo,
                                CAacDecoderDynamicData *dynamicData,
                                CAacDecoderCommonData *commonData) {
  channelInfo->pDynData = dynamicData;
  channelInfo->pComData = commonData;
}

struct ChannelReadHarness {
  CAacDecoderChannelInfo channelInfo = {};
  CAacDecoderDynamicData dynamicData = {};
  CAacDecoderCommonData commonData = {};

  ChannelReadHarness() {
    AttachDynamicAndCommonData(&channelInfo, &dynamicData, &commonData);
  }

  CErRvlcInfo &RvlcInfo() { return commonData.overlay.aac.erRvlcInfo; }
};

struct StereoElementHarness {
  CAacDecoderChannelInfo left = {};
  CAacDecoderChannelInfo right = {};
  CAacDecoderDynamicData leftDynamic = {};
  CAacDecoderDynamicData rightDynamic = {};
  CAacDecoderCommonData commonData = {};
  CAacDecoderStaticChannelInfo leftStatic = {};
  CAacDecoderStaticChannelInfo rightStatic = {};
  CAacDecoderChannelInfo *channels[2] = {};
  CAacDecoderStaticChannelInfo *staticChannels[2] = {};

  StereoElementHarness() {
    AttachDynamicAndCommonData(&left, &leftDynamic, &commonData);
    AttachDynamicAndCommonData(&right, &rightDynamic, &commonData);
    channels[0] = &left;
    channels[1] = &right;
    staticChannels[0] = &leftStatic;
    staticChannels[1] = &rightStatic;
  }
};

struct SingleElementHarness {
  CAacDecoderChannelInfo channelInfo = {};
  CAacDecoderDynamicData dynamicData = {};
  CAacDecoderCommonData commonData = {};
  CAacDecoderStaticChannelInfo staticInfo = {};
  CAacDecoderChannelInfo *channels[1] = {&channelInfo};
  CAacDecoderStaticChannelInfo *staticChannels[1] = {&staticInfo};

  SingleElementHarness() {
    AttachDynamicAndCommonData(&channelInfo, &dynamicData, &commonData);
  }
};

}  // namespace

TEST(CRvlcReadTest, ReadsLongBlockSideInfoWithoutNoiseOrEscapes) {
  std::array<UCHAR, 16> buffer = {};
  FDK_BITSTREAM bitstream =
      MakeReader(&buffer, {{1, 1}, {0x5a, 8}, {0x12b, 9}, {0, 1}});
  ChannelReadHarness harness;
  harness.channelInfo.icsInfo.WindowSequence = BLOCK_LONG;
  harness.channelInfo.icsInfo.WindowGroups = 1;
  harness.channelInfo.icsInfo.MaxSfBands = 3;

  CRvlc_Read(&harness.channelInfo, &bitstream);

  const CErRvlcInfo &rvlcInfo = harness.RvlcInfo();
  EXPECT_EQ(rvlcInfo.sf_concealment, 1);
  EXPECT_EQ(rvlcInfo.rev_global_gain, 0x5a);
  EXPECT_EQ(rvlcInfo.length_of_rvlc_sf, 0x12b);
  EXPECT_EQ(rvlcInfo.length_of_rvlc_sf_fwd, 0x12b);
  EXPECT_EQ(rvlcInfo.length_of_rvlc_sf_bwd, 0x12b);
  EXPECT_EQ(rvlcInfo.noise_used, 0);
  EXPECT_EQ(rvlcInfo.sf_escapes_present, 0);
  EXPECT_EQ(rvlcInfo.length_of_rvlc_escapes, -1);
}

TEST(CRvlcReadTest, ReadsShortBlockNoiseAndEscapeSideInfo) {
  std::array<UCHAR, 16> buffer = {};
  FDK_BITSTREAM bitstream = MakeReader(
      &buffer, {{0, 1}, {0x80, 8}, {0x345, 11}, {0x101, 9}, {1, 1},
                {0x2a, 8}, {0x123, 9}});
  ChannelReadHarness harness;
  harness.channelInfo.icsInfo.WindowSequence = BLOCK_SHORT;
  harness.channelInfo.icsInfo.WindowGroups = 2;
  harness.channelInfo.icsInfo.MaxSfBands = 2;
  harness.dynamicData.aCodeBook[17] = NOISE_HCB;

  CRvlc_Read(&harness.channelInfo, &bitstream);

  const CErRvlcInfo &rvlcInfo = harness.RvlcInfo();
  EXPECT_EQ(rvlcInfo.sf_concealment, 0);
  EXPECT_EQ(rvlcInfo.rev_global_gain, 0x80);
  EXPECT_EQ(rvlcInfo.length_of_rvlc_sf, 0x345 - 9);
  EXPECT_EQ(rvlcInfo.length_of_rvlc_sf_fwd, 0x345 - 9);
  EXPECT_EQ(rvlcInfo.length_of_rvlc_sf_bwd, 0x345 - 9);
  EXPECT_EQ(rvlcInfo.noise_used, 1);
  EXPECT_EQ(rvlcInfo.dpcm_noise_nrg, 0x101);
  EXPECT_EQ(rvlcInfo.sf_escapes_present, 1);
  EXPECT_EQ(rvlcInfo.length_of_rvlc_escapes, 0x2a);
  EXPECT_EQ(rvlcInfo.dpcm_noise_last_position, 0x123);
}

TEST(CRvlcElementCheckTest, PropagatesMsStereoFailureToBothChannels) {
  StereoElementHarness harness;
  harness.left.icsInfo.WindowSequence = BLOCK_SHORT;
  harness.right.icsInfo.WindowSequence = BLOCK_LONG;
  harness.leftDynamic.specificTo.aac.rvlcCurrentScaleFactorOK = 0;
  harness.rightDynamic.specificTo.aac.rvlcCurrentScaleFactorOK = 1;
  harness.commonData.jointStereoData.MsMaskPresent = 1;

  CRvlc_ElementCheck(harness.channels, harness.staticChannels, AC_ER_RVLC, 2);

  EXPECT_EQ(harness.leftDynamic.specificTo.aac.rvlcCurrentScaleFactorOK, 0);
  EXPECT_EQ(harness.rightDynamic.specificTo.aac.rvlcCurrentScaleFactorOK, 0);
  EXPECT_EQ(harness.leftStatic.concealmentInfo.rvlcPreviousBlockType, 0);
  EXPECT_EQ(harness.rightStatic.concealmentInfo.rvlcPreviousBlockType, 1);
  EXPECT_EQ(harness.leftStatic.concealmentInfo.rvlcPreviousScaleFactorOK, 0);
  EXPECT_EQ(harness.rightStatic.concealmentInfo.rvlcPreviousScaleFactorOK, 0);
}

TEST(CRvlcElementCheckTest, InvalidatesIntensityChannelWhenOtherChannelFailed) {
  StereoElementHarness harness;
  harness.leftDynamic.specificTo.aac.rvlcCurrentScaleFactorOK = 0;
  harness.rightDynamic.specificTo.aac.rvlcCurrentScaleFactorOK = 1;
  harness.rightDynamic.specificTo.aac.rvlcIntensityUsed = 1;

  CRvlc_ElementCheck(harness.channels, harness.staticChannels, AC_ER_RVLC, 2);

  EXPECT_EQ(harness.rightDynamic.specificTo.aac.rvlcCurrentScaleFactorOK, 0);
}

TEST(CRvlcElementCheckTest, LeavesStateUntouchedWhenStaticInfoIsMissing) {
  SingleElementHarness harness;
  harness.dynamicData.specificTo.aac.rvlcCurrentScaleFactorOK = 1;

  CRvlc_ElementCheck(harness.channels, nullptr, AC_ER_RVLC, 1);

  EXPECT_EQ(harness.dynamicData.specificTo.aac.rvlcCurrentScaleFactorOK, 1);
}

TEST(CRvlcElementCheckTest, ClearsPreviousScaleFactorStateWithoutRvlcFlag) {
  SingleElementHarness harness;
  harness.dynamicData.specificTo.aac.rvlcCurrentScaleFactorOK = 1;

  CRvlc_ElementCheck(harness.channels, harness.staticChannels, 0, 1);

  EXPECT_EQ(harness.staticInfo.concealmentInfo.rvlcPreviousScaleFactorOK, 0);
}
