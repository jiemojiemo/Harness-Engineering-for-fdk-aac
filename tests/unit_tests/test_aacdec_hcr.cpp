#include <array>

#include <gtest/gtest.h>

#define CHcr_Read CHcr_Read_for_test
#define HcrInit HcrInit_for_test
#define HcrDecoder HcrDecoder_for_test
#define CarryBitToBranchValue CarryBitToBranchValue_for_test
#define HcrMuteErroneousLines HcrMuteErroneousLines_for_test
#include "../../libAACdec/src/aacdec_hcr.cpp"
#undef CHcr_Read
#undef HcrInit
#undef HcrDecoder
#undef CarryBitToBranchValue
#undef HcrMuteErroneousLines

namespace {

FDK_BITSTREAM MakeReader(std::array<UCHAR, 8> *buffer,
                         UINT reorderedSpectralDataLength,
                         UINT longestCodewordLength) {
  FDK_BITSTREAM writer;
  FDKinitBitStream(&writer, buffer->data(), buffer->size(), 0, BS_WRITER);
  FDKwriteBits(&writer, reorderedSpectralDataLength, 14);
  FDKwriteBits(&writer, longestCodewordLength, 6);

  FDK_BITSTREAM reader;
  FDKinitBitStream(&reader, buffer->data(), buffer->size(),
                   FDKgetValidBits(&writer), BS_READER);
  return reader;
}

struct HcrReadHarness {
  CAacDecoderChannelInfo channel = {};
  CAacDecoderDynamicData dynamic = {};

  HcrReadHarness() { channel.pDynData = &dynamic; }
};

FDK_BITSTREAM MakeEmptyReader(std::array<UCHAR, 1> *buffer) {
  FDK_BITSTREAM reader;
  FDKinitBitStream(&reader, buffer->data(), buffer->size(), 0, BS_READER);
  return reader;
}

struct HcrInitHarness {
  CAacDecoderChannelInfo channel = {};
  CAacDecoderDynamicData dynamic = {};
  CErHcrInfo hcr = {};
  SamplingRateInfo samplingRateInfo = {};
  std::array<FIXP_DBL, 1024> spectrum = {};
  std::array<UCHAR, 1> buffer = {};

  HcrInitHarness() {
    channel.pDynData = &dynamic;
    channel.pSpectralCoefficient = spectrum.data();
    channel.icsInfo.WindowSequence = BLOCK_LONG;
    channel.icsInfo.WindowGroups = 1;
    channel.icsInfo.WindowGroupLength[0] = 1;
  }

  FDK_BITSTREAM Reader() { return MakeEmptyReader(&buffer); }
};

}  // namespace

TEST(CHcrReadTest, StoresValidLengthsForSingleChannelElements) {
  std::array<UCHAR, 8> buffer = {};
  FDK_BITSTREAM reader = MakeReader(&buffer, 120, 17);
  HcrReadHarness harness;

  CHcr_Read_for_test(&reader, &harness.channel, ID_SCE);

  EXPECT_EQ(harness.dynamic.specificTo.aac.lenOfReorderedSpectralData, 120);
  EXPECT_EQ(harness.dynamic.specificTo.aac.lenOfLongestCodeword, 17);
}

TEST(CHcrReadTest, ClampsPairElementLengthsToAllowedMaximums) {
  std::array<UCHAR, 8> buffer = {};
  FDK_BITSTREAM reader = MakeReader(&buffer, 0x3fff, 0x3f);
  HcrReadHarness harness;

  CHcr_Read_for_test(&reader, &harness.channel, ID_CPE);

  EXPECT_EQ(harness.dynamic.specificTo.aac.lenOfReorderedSpectralData,
            CPE_TOP_LENGTH);
  EXPECT_EQ(harness.dynamic.specificTo.aac.lenOfLongestCodeword,
            LEN_OF_LONGEST_CW_TOP_LENGTH);
}

TEST(CHcrReadTest, ClampsSingleChannelLengthsToAllowedMaximum) {
  std::array<UCHAR, 8> buffer = {};
  FDK_BITSTREAM reader = MakeReader(&buffer, 0x3fff, 12);
  HcrReadHarness harness;

  CHcr_Read_for_test(&reader, &harness.channel, ID_LFE);

  EXPECT_EQ(harness.dynamic.specificTo.aac.lenOfReorderedSpectralData,
            SCE_TOP_LENGTH);
  EXPECT_EQ(harness.dynamic.specificTo.aac.lenOfLongestCodeword, 12);
}

TEST(CHcrReadTest, LeavesReorderedLengthClearedForUnsupportedElementType) {
  std::array<UCHAR, 8> buffer = {};
  FDK_BITSTREAM reader = MakeReader(&buffer, 200, 9);
  HcrReadHarness harness;

  CHcr_Read_for_test(&reader, &harness.channel, ID_DSE);

  EXPECT_EQ(harness.dynamic.specificTo.aac.lenOfReorderedSpectralData, 0);
  EXPECT_EQ(harness.dynamic.specificTo.aac.lenOfLongestCodeword, 9);
}

TEST(CarryBitToBranchValueTest, SelectsLeftBranchAndClearsTerminalBit) {
  UINT branchValue = 0;
  UINT branchNode = 0;
  const UINT treeNode = (0x5aaU << LEFT_OFFSET) | 0x123U;

  CarryBitToBranchValue_for_test(0, treeNode, &branchValue, &branchNode);

  EXPECT_EQ(branchNode, 0x5aaU);
  EXPECT_EQ(branchValue, 0x1aaU);
}

TEST(CarryBitToBranchValueTest, SelectsRightBranchAndClearsTerminalBit) {
  UINT branchValue = 0;
  UINT branchNode = 0;
  const UINT treeNode = (0x321U << LEFT_OFFSET) | 0x6bcU;

  CarryBitToBranchValue_for_test(1, treeNode, &branchValue, &branchNode);

  EXPECT_EQ(branchNode, 0x6bcU);
  EXPECT_EQ(branchValue, 0x2bcU);
}

TEST(HcrErrorDetectorTest, ShortSideInfoAcceptsValidCodebookAndLineCount) {
  UINT errorWord = 0;

  errDetectorInHcrSideinfoShrt(ESCBOOK, 1024, &errorWord);

  EXPECT_EQ(errorWord, 0U);
}

TEST(HcrErrorDetectorTest, ShortSideInfoRejectsScalefactorCodebookAndLineCount) {
  UINT errorWord = 0;

  errDetectorInHcrSideinfoShrt(BOOKSCL, -1, &errorWord);

  EXPECT_EQ(errorWord,
            CB_OUT_OF_RANGE_SHORT_BLOCK | LINE_IN_SECT_OUT_OF_RANGE_SHORT_BLOCK);
}

TEST(HcrErrorDetectorTest, LengthCheckRejectsLongestCodewordAboveDataLength) {
  UINT errorWord = 0;

  errDetectorInHcrLengths(22, 21, &errorWord);

  EXPECT_EQ(errorWord, HCR_SI_LENGTHS_FAILURE);
}

TEST(HcrErrorDetectorTest, LengthCheckAcceptsEqualLengths) {
  UINT errorWord = 0;

  errDetectorInHcrLengths(22, 22, &errorWord);

  EXPECT_EQ(errorWord, 0U);
}

TEST(HcrInitTest, LongBlockCopiesSideInfoAndNormalizesVirtualCodebooks) {
  HcrInitHarness harness;
  harness.dynamic.specificTo.aac.lenOfReorderedSpectralData = 24;
  harness.dynamic.specificTo.aac.lenOfLongestCodeword = 12;
  harness.dynamic.specificTo.aac.numberSection = 4;
  harness.dynamic.specificTo.aac.aCodeBooks4Hcr[0] = ESCBOOK;
  harness.dynamic.specificTo.aac.aCodeBooks4Hcr[1] = NOISE_HCB;
  harness.dynamic.specificTo.aac.aCodeBooks4Hcr[2] = INTENSITY_HCB;
  harness.dynamic.specificTo.aac.aCodeBooks4Hcr[3] = INTENSITY_HCB2;
  harness.dynamic.specificTo.aac.aNumLineInSec4Hcr[0] = 4;
  harness.dynamic.specificTo.aac.aNumLineInSec4Hcr[1] = 8;
  harness.dynamic.specificTo.aac.aNumLineInSec4Hcr[2] = 12;
  harness.dynamic.specificTo.aac.aNumLineInSec4Hcr[3] = 16;
  FDK_BITSTREAM reader = harness.Reader();

  const UINT error =
      HcrInit_for_test(&harness.hcr, &harness.channel,
                       &harness.samplingRateInfo, &reader);

  EXPECT_EQ(error, 0U);
  EXPECT_EQ(harness.hcr.decInOut.lengthOfReorderedSpectralData, 24);
  EXPECT_EQ(harness.hcr.decInOut.lengthOfLongestCodeword, 12);
  EXPECT_EQ(harness.hcr.decInOut.numSection, 4);
  EXPECT_EQ(harness.hcr.decInOut.pQuantizedSpectralCoefficientsBase,
            harness.spectrum.data());
  EXPECT_EQ(harness.dynamic.specificTo.aac.aCodeBooks4Hcr[0], ESCBOOK);
  EXPECT_EQ(harness.dynamic.specificTo.aac.aCodeBooks4Hcr[1], ZERO_HCB);
  EXPECT_EQ(harness.dynamic.specificTo.aac.aCodeBooks4Hcr[2], ZERO_HCB);
  EXPECT_EQ(harness.dynamic.specificTo.aac.aCodeBooks4Hcr[3], ZERO_HCB);
}

TEST(HcrInitTest, LongBlockRejectsInvalidSectionCountBeforeScanningSections) {
  HcrInitHarness harness;
  harness.dynamic.specificTo.aac.lenOfReorderedSpectralData = 8;
  harness.dynamic.specificTo.aac.lenOfLongestCodeword = 4;
  harness.dynamic.specificTo.aac.numberSection = 0;
  FDK_BITSTREAM reader = harness.Reader();

  const UINT error =
      HcrInit_for_test(&harness.hcr, &harness.channel,
                       &harness.samplingRateInfo, &reader);

  EXPECT_EQ(error, (UINT)NUM_SECT_OUT_OF_RANGE_LONG_BLOCK);
  EXPECT_EQ(harness.hcr.decInOut.numSection, 0);
}

TEST(HcrInitTest, LongBlockAccumulatesLengthCodebookAndLineErrors) {
  HcrInitHarness harness;
  harness.dynamic.specificTo.aac.lenOfReorderedSpectralData = 5;
  harness.dynamic.specificTo.aac.lenOfLongestCodeword = 6;
  harness.dynamic.specificTo.aac.numberSection = 2;
  harness.dynamic.specificTo.aac.aCodeBooks4Hcr[0] = BOOKSCL;
  harness.dynamic.specificTo.aac.aCodeBooks4Hcr[1] = MAX_CB_CHECK;
  harness.dynamic.specificTo.aac.aNumLineInSec4Hcr[0] = 0;
  harness.dynamic.specificTo.aac.aNumLineInSec4Hcr[1] = 1025;
  FDK_BITSTREAM reader = harness.Reader();

  const UINT error =
      HcrInit_for_test(&harness.hcr, &harness.channel,
                       &harness.samplingRateInfo, &reader);

  EXPECT_EQ(error, (UINT)(HCR_SI_LENGTHS_FAILURE |
                          CB_OUT_OF_RANGE_LONG_BLOCK |
                          LINE_IN_SECT_OUT_OF_RANGE_LONG_BLOCK));
}

TEST(HcrMuteErroneousLinesTest, MutesOnlyInvalidSpectralValues) {
  std::array<FIXP_DBL, 1024> spectrum = {};
  CErHcrInfo hcr = {};
  spectrum[7] = (FIXP_DBL)Q_VALUE_INVALID;
  spectrum[8] = (FIXP_DBL)-4;
  hcr.decInOut.pQuantizedSpectralCoefficientsBase = spectrum.data();

  HcrMuteErroneousLines_for_test(&hcr);

  EXPECT_EQ(spectrum[7], FL2FXCONST_DBL(0.0f));
  EXPECT_EQ(spectrum[8], (FIXP_DBL)-4);
}
