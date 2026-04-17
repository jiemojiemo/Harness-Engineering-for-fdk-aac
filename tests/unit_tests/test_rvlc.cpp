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

}  // namespace

TEST(CRvlcReadTest, ReadsLongBlockSideInfoWithoutNoiseOrEscapes) {
  std::array<UCHAR, 16> buffer = {};
  FDK_BITSTREAM bitstream =
      MakeReader(&buffer, {{1, 1}, {0x5a, 8}, {0x12b, 9}, {0, 1}});
  CAacDecoderChannelInfo channelInfo = {};
  CAacDecoderDynamicData dynamicData = {};
  CAacDecoderCommonData commonData = {};
  AttachDynamicAndCommonData(&channelInfo, &dynamicData, &commonData);
  channelInfo.icsInfo.WindowSequence = BLOCK_LONG;
  channelInfo.icsInfo.WindowGroups = 1;
  channelInfo.icsInfo.MaxSfBands = 3;

  CRvlc_Read(&channelInfo, &bitstream);

  const CErRvlcInfo &rvlcInfo = commonData.overlay.aac.erRvlcInfo;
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
  CAacDecoderChannelInfo channelInfo = {};
  CAacDecoderDynamicData dynamicData = {};
  CAacDecoderCommonData commonData = {};
  AttachDynamicAndCommonData(&channelInfo, &dynamicData, &commonData);
  channelInfo.icsInfo.WindowSequence = BLOCK_SHORT;
  channelInfo.icsInfo.WindowGroups = 2;
  channelInfo.icsInfo.MaxSfBands = 2;
  dynamicData.aCodeBook[17] = NOISE_HCB;

  CRvlc_Read(&channelInfo, &bitstream);

  const CErRvlcInfo &rvlcInfo = commonData.overlay.aac.erRvlcInfo;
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
  CAacDecoderChannelInfo left = {};
  CAacDecoderChannelInfo right = {};
  CAacDecoderDynamicData leftDynamic = {};
  CAacDecoderDynamicData rightDynamic = {};
  CAacDecoderCommonData commonData = {};
  CAacDecoderStaticChannelInfo leftStatic = {};
  CAacDecoderStaticChannelInfo rightStatic = {};
  AttachDynamicAndCommonData(&left, &leftDynamic, &commonData);
  AttachDynamicAndCommonData(&right, &rightDynamic, &commonData);
  left.icsInfo.WindowSequence = BLOCK_SHORT;
  right.icsInfo.WindowSequence = BLOCK_LONG;
  leftDynamic.specificTo.aac.rvlcCurrentScaleFactorOK = 0;
  rightDynamic.specificTo.aac.rvlcCurrentScaleFactorOK = 1;
  commonData.jointStereoData.MsMaskPresent = 1;
  CAacDecoderChannelInfo *channels[] = {&left, &right};
  CAacDecoderStaticChannelInfo *staticChannels[] = {&leftStatic, &rightStatic};

  CRvlc_ElementCheck(channels, staticChannels, AC_ER_RVLC, 2);

  EXPECT_EQ(leftDynamic.specificTo.aac.rvlcCurrentScaleFactorOK, 0);
  EXPECT_EQ(rightDynamic.specificTo.aac.rvlcCurrentScaleFactorOK, 0);
  EXPECT_EQ(leftStatic.concealmentInfo.rvlcPreviousBlockType, 0);
  EXPECT_EQ(rightStatic.concealmentInfo.rvlcPreviousBlockType, 1);
  EXPECT_EQ(leftStatic.concealmentInfo.rvlcPreviousScaleFactorOK, 0);
  EXPECT_EQ(rightStatic.concealmentInfo.rvlcPreviousScaleFactorOK, 0);
}

TEST(CRvlcElementCheckTest, InvalidatesIntensityChannelWhenOtherChannelFailed) {
  CAacDecoderChannelInfo left = {};
  CAacDecoderChannelInfo right = {};
  CAacDecoderDynamicData leftDynamic = {};
  CAacDecoderDynamicData rightDynamic = {};
  CAacDecoderCommonData commonData = {};
  CAacDecoderStaticChannelInfo leftStatic = {};
  CAacDecoderStaticChannelInfo rightStatic = {};
  AttachDynamicAndCommonData(&left, &leftDynamic, &commonData);
  AttachDynamicAndCommonData(&right, &rightDynamic, &commonData);
  leftDynamic.specificTo.aac.rvlcCurrentScaleFactorOK = 0;
  rightDynamic.specificTo.aac.rvlcCurrentScaleFactorOK = 1;
  rightDynamic.specificTo.aac.rvlcIntensityUsed = 1;
  CAacDecoderChannelInfo *channels[] = {&left, &right};
  CAacDecoderStaticChannelInfo *staticChannels[] = {&leftStatic, &rightStatic};

  CRvlc_ElementCheck(channels, staticChannels, AC_ER_RVLC, 2);

  EXPECT_EQ(rightDynamic.specificTo.aac.rvlcCurrentScaleFactorOK, 0);
}

TEST(CRvlcElementCheckTest, LeavesStateUntouchedWhenStaticInfoIsMissing) {
  CAacDecoderChannelInfo channelInfo = {};
  CAacDecoderDynamicData dynamicData = {};
  CAacDecoderCommonData commonData = {};
  AttachDynamicAndCommonData(&channelInfo, &dynamicData, &commonData);
  dynamicData.specificTo.aac.rvlcCurrentScaleFactorOK = 1;
  CAacDecoderChannelInfo *channels[] = {&channelInfo};

  CRvlc_ElementCheck(channels, nullptr, AC_ER_RVLC, 1);

  EXPECT_EQ(dynamicData.specificTo.aac.rvlcCurrentScaleFactorOK, 1);
}

TEST(CRvlcElementCheckTest, ClearsPreviousScaleFactorStateWithoutRvlcFlag) {
  CAacDecoderChannelInfo channelInfo = {};
  CAacDecoderDynamicData dynamicData = {};
  CAacDecoderCommonData commonData = {};
  CAacDecoderStaticChannelInfo staticInfo = {};
  AttachDynamicAndCommonData(&channelInfo, &dynamicData, &commonData);
  dynamicData.specificTo.aac.rvlcCurrentScaleFactorOK = 1;
  CAacDecoderChannelInfo *channels[] = {&channelInfo};
  CAacDecoderStaticChannelInfo *staticChannels[] = {&staticInfo};

  CRvlc_ElementCheck(channels, staticChannels, 0, 1);

  EXPECT_EQ(staticInfo.concealmentInfo.rvlcPreviousScaleFactorOK, 0);
}
