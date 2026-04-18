#include <array>
#include <initializer_list>
#include <utility>

#include <gtest/gtest.h>

#include "rvlc.h"

#define CRvlc_Read CRvlc_Read_for_test
#define CRvlc_Decode CRvlc_Decode_for_test
#define CRvlc_ElementCheck CRvlc_ElementCheck_for_test
#define decodeRVLCodeword decodeRVLCodeword_for_test
#include "../../libAACdec/src/rvlc.cpp"
#undef decodeRVLCodeword
#undef CRvlc_ElementCheck
#undef CRvlc_Decode
#undef CRvlc_Read

namespace {

constexpr UINT Leaf(UINT value) { return TEST_BIT_10 | value; }

constexpr UINT OneBitTree(UINT zeroValue, UINT oneValue) {
  return (Leaf(zeroValue) << LEFT_OFFSET) | Leaf(oneValue);
}

template <size_t Size>
FDK_BITSTREAM MakeReader(
    std::array<UCHAR, Size> *buffer,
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

void AttachOneBitRvlTree(CErRvlcInfo *rvlcInfo, const UINT *tree,
                         SHORT *bitCount, INT *bitstreamIndex,
                         UCHAR direction, INT validBits) {
  rvlcInfo->pHuffTreeRvlCodewds = tree;
  rvlcInfo->pRvlBitCnt_RVL = bitCount;
  rvlcInfo->pBitstrIndxRvl_RVL = bitstreamIndex;
  rvlcInfo->direction = direction;
  rvlcInfo->bsAnchor = validBits;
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

TEST(RvlcCodewordTest, DecodesOneBitCodewordAndReportsForwardErrors) {
  constexpr UINT tree[] = {
      OneBitTree(TABLE_OFFSET + 2, MAX_ALLOWED_DPCM_INDEX + 1)};
  std::array<UCHAR, 16> buffer = {};
  FDK_BITSTREAM bitstream = MakeReader(&buffer, {{0, 1}, {1, 1}, {0, 1}});
  CErRvlcInfo rvlcInfo = {};
  SHORT bitCount = 1;
  INT bitstreamIndex = 0;
  AttachOneBitRvlTree(&rvlcInfo, tree, &bitCount, &bitstreamIndex, FWD,
                      FDKgetValidBits(&bitstream));

  EXPECT_EQ(decodeRVLCodeword_for_test(&bitstream, &rvlcInfo),
            TABLE_OFFSET + 2);
  EXPECT_EQ(bitCount, 0);
  EXPECT_EQ(bitstreamIndex, 1);
  EXPECT_EQ(rvlcInfo.errorLogRvlc, 0u);

  bitCount = 1;
  EXPECT_EQ(decodeRVLCodeword_for_test(&bitstream, &rvlcInfo), -1);
  EXPECT_NE(rvlcInfo.errorLogRvlc & RVLC_ERROR_FORBIDDEN_CW_DETECTED_FWD, 0u);

  rvlcInfo.errorLogRvlc = 0;
  bitCount = 0;
  EXPECT_EQ(decodeRVLCodeword_for_test(&bitstream, &rvlcInfo), -1);
  EXPECT_NE(rvlcInfo.errorLogRvlc &
                RVLC_ERROR_RVL_SUM_BIT_COUNTER_BELOW_ZERO_FWD,
            0u);
}

TEST(RvlcCodewordTest, DecodesBackwardCodewordAndReportsBackwardErrors) {
  constexpr UINT tree[] = {
      OneBitTree(TABLE_OFFSET + 1, MAX_ALLOWED_DPCM_INDEX + 1)};
  std::array<UCHAR, 16> buffer = {};
  FDK_BITSTREAM bitstream = MakeReader(&buffer, {{1, 1}, {0, 1}});
  CErRvlcInfo rvlcInfo = {};
  SHORT bitCount = 1;
  INT bitstreamIndex = 1;
  AttachOneBitRvlTree(&rvlcInfo, tree, &bitCount, &bitstreamIndex, BWD,
                      FDKgetValidBits(&bitstream));

  EXPECT_EQ(decodeRVLCodeword_for_test(&bitstream, &rvlcInfo),
            TABLE_OFFSET + 1);
  EXPECT_EQ(bitCount, 0);
  EXPECT_EQ(bitstreamIndex, 0);

  bitCount = 1;
  EXPECT_EQ(decodeRVLCodeword_for_test(&bitstream, &rvlcInfo), -1);
  EXPECT_NE(rvlcInfo.errorLogRvlc & RVLC_ERROR_FORBIDDEN_CW_DETECTED_BWD, 0u);
}

TEST(RvlcEscapeTest, DecodesEscapeWordsAndMarksInvalidTree) {
  constexpr UINT escapeTree[] = {OneBitTree(3, 4)};
  std::array<UCHAR, 16> buffer = {};
  FDK_BITSTREAM bitstream = MakeReader(&buffer, {{0, 1}, {1, 1}});
  CErRvlcInfo rvlcInfo = {};
  SHORT escapes[4] = {};
  rvlcInfo.pHuffTreeRvlcEscape = escapeTree;
  rvlcInfo.length_of_rvlc_escapes = 2;
  rvlcInfo.bsAnchor = FDKgetValidBits(&bitstream);

  rvlcDecodeEscapes(&rvlcInfo, escapes, &bitstream);

  EXPECT_EQ(escapes[0], 3);
  EXPECT_EQ(escapes[1], 4);
  EXPECT_EQ(rvlcInfo.numDecodedEscapeWordsEsc, 2);
  EXPECT_EQ(rvlcInfo.length_of_rvlc_escapes, 0);

  constexpr UINT nonTerminatingTree[] = {0};
  std::array<UCHAR, 16> invalidBuffer = {};
  FDK_BITSTREAM invalidBitstream = MakeReader(&invalidBuffer, {{0, 20}});
  CErRvlcInfo invalidInfo = {};
  SHORT invalidEscapes[2] = {};
  invalidInfo.pHuffTreeRvlcEscape = nonTerminatingTree;
  invalidInfo.length_of_rvlc_escapes = MAX_LEN_RVLC_ESCAPE_WORD;
  invalidInfo.bsAnchor = FDKgetValidBits(&invalidBitstream);

  rvlcDecodeEscapes(&invalidInfo, invalidEscapes, &invalidBitstream);

  EXPECT_EQ(invalidInfo.numDecodedEscapeWordsEsc, 0);
  EXPECT_NE(invalidInfo.errorLogRvlc & RVLC_ERROR_ALL_ESCAPE_WORDS_INVALID,
            0u);
}

TEST(RvlcInitTest, ClearsScratchStateAndSkipsRvlcPayloads) {
  std::array<UCHAR, 16> buffer = {};
  FDK_BITSTREAM bitstream = MakeReader(&buffer, {{0, 5}});
  ChannelReadHarness harness;
  CErRvlcInfo &rvlcInfo = harness.RvlcInfo();
  rvlcInfo.length_of_rvlc_sf = 3;
  rvlcInfo.sf_escapes_present = 1;
  rvlcInfo.length_of_rvlc_escapes = 2;
  rvlcInfo.numDecodedEscapeWordsEsc = 9;
  rvlcInfo.errorLogRvlc = 0xffffffffu;
  harness.commonData.overlay.aac.aRvlcScfEsc[0] = 7;
  harness.commonData.overlay.aac.aRvlcScfFwd[0] = 8;
  harness.commonData.overlay.aac.aRvlcScfBwd[0] = 9;
  harness.dynamicData.aScaleFactor[0] = 10;

  rvlcInit(&rvlcInfo, &harness.channelInfo, &bitstream);

  EXPECT_EQ(rvlcInfo.numDecodedEscapeWordsEsc, 0);
  EXPECT_EQ(rvlcInfo.errorLogRvlc, 0u);
  EXPECT_EQ(rvlcInfo.conceal_max, CONCEAL_MAX_INIT);
  EXPECT_EQ(rvlcInfo.conceal_min, CONCEAL_MIN_INIT);
  EXPECT_EQ(rvlcInfo.bsAnchor, 5);
  EXPECT_EQ(rvlcInfo.bitstreamIndexRvlFwd, 0);
  EXPECT_EQ(rvlcInfo.bitstreamIndexRvlBwd, 2);
  EXPECT_EQ(rvlcInfo.bitstreamIndexEsc, 3);
  EXPECT_EQ(FDKgetValidBits(&bitstream), 0u);
  EXPECT_EQ(harness.commonData.overlay.aac.aRvlcScfEsc[0], 0);
  EXPECT_EQ(harness.commonData.overlay.aac.aRvlcScfFwd[0], 0);
  EXPECT_EQ(harness.commonData.overlay.aac.aRvlcScfBwd[0], 0);
  EXPECT_EQ(harness.dynamicData.aScaleFactor[0], 0);
}

TEST(RvlcDecodeDirectionTest, ForwardCoversZeroIntensityNoiseAndScalefactors) {
  constexpr UINT tree[] = {OneBitTree(TABLE_OFFSET + 1, TABLE_OFFSET - 1)};
  std::array<UCHAR, 16> buffer = {};
  FDK_BITSTREAM bitstream =
      MakeReader(&buffer, {{0, 1}, {0, 1}, {0, 1}, {0, 1}});
  ChannelReadHarness harness;
  CErRvlcInfo &rvlcInfo = harness.RvlcInfo();
  rvlcInfo.numWindowGroups = 1;
  rvlcInfo.maxSfbTransmitted = 4;
  rvlcInfo.pHuffTreeRvlCodewds = tree;
  rvlcInfo.length_of_rvlc_sf_fwd = 3;
  rvlcInfo.length_of_rvlc_escapes = 0;
  rvlcInfo.conceal_max = CONCEAL_MAX_INIT;
  rvlcInfo.conceal_max_esc = CONCEAL_MAX_INIT;
  rvlcInfo.bsAnchor = FDKgetValidBits(&bitstream);
  harness.dynamicData.RawDataInfo.GlobalGain = 110;
  harness.dynamicData.aCodeBook[0] = ZERO_HCB;
  harness.dynamicData.aCodeBook[1] = INTENSITY_HCB;
  harness.dynamicData.aCodeBook[2] = NOISE_HCB;
  harness.dynamicData.aCodeBook[3] = 1;
  rvlcInfo.dpcm_noise_nrg = 2;

  rvlcDecodeForward(&rvlcInfo, &harness.channelInfo, &bitstream);

  EXPECT_EQ(harness.commonData.overlay.aac.aRvlcScfFwd[0], 0);
  EXPECT_EQ(harness.commonData.overlay.aac.aRvlcScfFwd[1], -99);
  EXPECT_EQ(harness.commonData.overlay.aac.aRvlcScfFwd[2], -234);
  EXPECT_EQ(harness.commonData.overlay.aac.aRvlcScfFwd[3], 11);
  EXPECT_EQ(rvlcInfo.length_of_rvlc_sf_fwd, 0);
  EXPECT_EQ(rvlcInfo.first_noise_band, 2);
  EXPECT_EQ(rvlcInfo.lastIs, -99);
  EXPECT_EQ(rvlcInfo.lastNrg, -334);
  EXPECT_EQ(rvlcInfo.lastScf, 11);
  EXPECT_EQ(rvlcInfo.dpcm_is_last_position, 1);
  EXPECT_EQ(harness.channelInfo.data.aac.PnsData.pnsUsed[2], 1);
}

TEST(RvlcDecodeDirectionTest, BackwardCoversGroupedOffsetsAndCodebookClasses) {
  constexpr UINT tree[] = {OneBitTree(TABLE_OFFSET + 1, TABLE_OFFSET - 1)};
  std::array<UCHAR, 16> buffer = {};
  FDK_BITSTREAM bitstream = MakeReader(
      &buffer, {{0, 1}, {0, 1}, {0, 1}, {0, 1}, {0, 1}});
  ChannelReadHarness harness;
  CErRvlcInfo &rvlcInfo = harness.RvlcInfo();
  rvlcInfo.numWindowGroups = 2;
  rvlcInfo.maxSfbTransmitted = 2;
  rvlcInfo.pHuffTreeRvlCodewds = tree;
  rvlcInfo.length_of_rvlc_sf_bwd = 3;
  rvlcInfo.length_of_rvlc_escapes = 0;
  rvlcInfo.numDecodedEscapeWordsEsc = 1;
  rvlcInfo.conceal_min = CONCEAL_MIN_INIT;
  rvlcInfo.conceal_min_esc = CONCEAL_MIN_INIT;
  rvlcInfo.intensity_used = 1;
  rvlcInfo.dpcm_is_last_position = 2;
  rvlcInfo.rev_global_gain = 113;
  rvlcInfo.dpcm_noise_nrg = 3;
  rvlcInfo.dpcm_noise_last_position = 4;
  rvlcInfo.first_noise_band = 16;
  rvlcInfo.bsAnchor = FDKgetValidBits(&bitstream);
  rvlcInfo.bitstreamIndexRvlBwd = 4;
  harness.dynamicData.RawDataInfo.GlobalGain = 110;
  harness.dynamicData.aCodeBook[0] = 1;
  harness.dynamicData.aCodeBook[1] = ZERO_HCB;
  harness.dynamicData.aCodeBook[16] = NOISE_HCB;
  harness.dynamicData.aCodeBook[17] = INTENSITY_HCB2;

  rvlcDecodeBackward(&rvlcInfo, &harness.channelInfo, &bitstream);

  EXPECT_EQ(harness.commonData.overlay.aac.aRvlcScfBwd[17], -98);
  EXPECT_EQ(harness.commonData.overlay.aac.aRvlcScfBwd[16], -333);
  EXPECT_EQ(harness.commonData.overlay.aac.aRvlcScfBwd[1], 0);
  EXPECT_EQ(harness.commonData.overlay.aac.aRvlcScfBwd[0], 13);
  EXPECT_EQ(rvlcInfo.length_of_rvlc_sf_bwd, 0);
  EXPECT_EQ(rvlcInfo.firstIs, -99);
  EXPECT_EQ(rvlcInfo.firstNrg, -333);
  EXPECT_EQ(rvlcInfo.firstScf, 12);
}

TEST(RvlcFinalErrorDetectionTest, StoresDecodedScalefactorsWhenNoErrorExists) {
  ChannelReadHarness harness;
  CAacDecoderStaticChannelInfo staticInfo = {};
  CErRvlcInfo &rvlcInfo = harness.RvlcInfo();
  harness.channelInfo.icsInfo.WindowSequence = BLOCK_LONG;
  harness.dynamicData.RawDataInfo.GlobalGain = 110;
  harness.dynamicData.aCodeBook[0] = 1;
  harness.dynamicData.aCodeBook[1] = NOISE_HCB;
  harness.commonData.overlay.aac.aRvlcScfFwd[0] = 12;
  harness.commonData.overlay.aac.aRvlcScfFwd[1] = -231;
  rvlcInfo.numWindowGroups = 1;
  rvlcInfo.maxSfbTransmitted = 2;
  rvlcInfo.rev_global_gain = 112;
  rvlcInfo.sf_used = 1;
  rvlcInfo.firstScf = 10;
  rvlcInfo.lastScf = 12;
  rvlcInfo.conceal_min = CONCEAL_MIN_INIT;
  rvlcInfo.conceal_max = CONCEAL_MAX_INIT;

  rvlcFinalErrorDetection(&harness.channelInfo, &staticInfo);

  EXPECT_EQ(harness.dynamicData.specificTo.aac.rvlcCurrentScaleFactorOK, 1);
  EXPECT_EQ(harness.dynamicData.aScaleFactor[0], 12);
  EXPECT_EQ(harness.dynamicData.aScaleFactor[1], -231);
  EXPECT_EQ(staticInfo.concealmentInfo.aRvlcPreviousScaleFactor[1], -231);
  EXPECT_EQ(staticInfo.concealmentInfo.aRvlcPreviousCodebook[0], 1);
  EXPECT_EQ(staticInfo.concealmentInfo.aRvlcPreviousCodebook[1], NOISE_HCB);
  EXPECT_EQ(staticInfo.concealmentInfo.aRvlcPreviousCodebook[2], ZERO_HCB);
}

TEST(RvlcFinalErrorDetectionTest, FallsBackToFrameConcealmentForLengthError) {
  ChannelReadHarness harness;
  CAacDecoderStaticChannelInfo staticInfo = {};
  CErRvlcInfo &rvlcInfo = harness.RvlcInfo();
  harness.channelInfo.icsInfo.WindowSequence = BLOCK_SHORT;
  harness.dynamicData.aScaleFactor[0] = 7;
  harness.dynamicData.aScaleFactor[1] = 8;
  rvlcInfo.numWindowGroups = 1;
  rvlcInfo.maxSfbTransmitted = 2;
  rvlcInfo.length_of_rvlc_sf_fwd = 1;
  rvlcInfo.conceal_min = CONCEAL_MIN_INIT;
  rvlcInfo.conceal_max = CONCEAL_MAX_INIT;

  rvlcFinalErrorDetection(&harness.channelInfo, &staticInfo);

  EXPECT_EQ(harness.dynamicData.specificTo.aac.rvlcCurrentScaleFactorOK, 0);
  EXPECT_EQ(harness.dynamicData.aScaleFactor[0], 0);
  EXPECT_EQ(harness.dynamicData.aScaleFactor[1], 0);
}
