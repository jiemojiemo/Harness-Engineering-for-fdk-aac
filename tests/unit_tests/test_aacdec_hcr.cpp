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
