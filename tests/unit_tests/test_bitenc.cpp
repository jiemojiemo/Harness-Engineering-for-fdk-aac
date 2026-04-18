#include <array>

#include <gtest/gtest.h>

#define FDKaacEnc_writeExtensionData FDKaacEnc_writeExtensionData_for_test
#define FDKaacEnc_ChannelElementWrite FDKaacEnc_ChannelElementWrite_for_test
#define FDKaacEnc_WriteBitstream FDKaacEnc_WriteBitstream_for_test
#include "../../libAACenc/src/bitenc.cpp"
#undef FDKaacEnc_writeExtensionData
#undef FDKaacEnc_ChannelElementWrite
#undef FDKaacEnc_WriteBitstream

namespace {

struct WriterReaderHarness {
  std::array<UCHAR, 1024> buffer = {};
  FDK_BITSTREAM writer = {};
  FDK_BITSTREAM reader = {};

  WriterReaderHarness() {
    FDKinitBitStream(&writer, buffer.data(), buffer.size(), 0, BS_WRITER);
  }

  HANDLE_FDK_BITSTREAM ResetReader() {
    FDKinitBitStream(&reader, buffer.data(), buffer.size(), FDKgetValidBits(&writer),
                     BS_READER);
    return &reader;
  }
};

SECTION_DATA MakeSectionData() {
  SECTION_DATA sectionData = {};
  sectionData.firstScf = 0;
  sectionData.noOfSections = 4;

  sectionData.huffsection[0].codeBook = CODE_BOOK_ZERO_NO;
  sectionData.huffsection[0].sfbStart = 0;
  sectionData.huffsection[0].sfbCnt = 1;

  sectionData.huffsection[1].codeBook = CODE_BOOK_IS_IN_PHASE_NO;
  sectionData.huffsection[1].sfbStart = 1;
  sectionData.huffsection[1].sfbCnt = 2;

  sectionData.huffsection[2].codeBook = CODE_BOOK_PNS_NO;
  sectionData.huffsection[2].sfbStart = 3;
  sectionData.huffsection[2].sfbCnt = 2;

  sectionData.huffsection[3].codeBook = CODE_BOOK_1_NO;
  sectionData.huffsection[3].sfbStart = 5;
  sectionData.huffsection[3].sfbCnt = 3;

  return sectionData;
}

TEST(BitencHelpersTest, EncodesGlobalGainUsingScalefactorAndMdctScale) {
  WriterReaderHarness harness;

  EXPECT_EQ(FDKaacEnc_encodeGlobalGain(120, 5, &harness.writer, 2), 8);

  HANDLE_FDK_BITSTREAM reader = harness.ResetReader();
  EXPECT_EQ(FDKreadBits(reader, 8), 27u);
}

TEST(BitencHelpersTest, ReportsGlobalGainBitCountWithoutBitstream) {
  EXPECT_EQ(FDKaacEnc_encodeGlobalGain(100, 0, nullptr, 0), 8);
}

TEST(BitencHelpersTest, EncodesIcsInfoForLongShortAndEldBlocks) {
  {
    WriterReaderHarness harness;
    EXPECT_EQ(FDKaacEnc_encodeIcsInfo(LONG_WINDOW, KBD_WINDOW, 0, 42,
                                      &harness.writer, 0),
              11);

    HANDLE_FDK_BITSTREAM reader = harness.ResetReader();
    EXPECT_EQ(FDKreadBits(reader, 1), 0u);
    EXPECT_EQ(FDKreadBits(reader, 2), static_cast<UINT>(LONG_WINDOW));
    EXPECT_EQ(FDKreadBits(reader, 1), static_cast<UINT>(KBD_WINDOW));
    EXPECT_EQ(FDKreadBits(reader, 6), 42u);
    EXPECT_EQ(FDKreadBits(reader, 1), 0u);
  }

  {
    WriterReaderHarness harness;
    EXPECT_EQ(FDKaacEnc_encodeIcsInfo(SHORT_WINDOW, LOL_WINDOW, 0x55, 12,
                                      &harness.writer, 0),
              15);

    HANDLE_FDK_BITSTREAM reader = harness.ResetReader();
    EXPECT_EQ(FDKreadBits(reader, 1), 0u);
    EXPECT_EQ(FDKreadBits(reader, 2), static_cast<UINT>(SHORT_WINDOW));
    EXPECT_EQ(FDKreadBits(reader, 1), static_cast<UINT>(KBD_WINDOW));
    EXPECT_EQ(FDKreadBits(reader, 4), 12u);
    EXPECT_EQ(FDKreadBits(reader, TRANS_FAC - 1), 0x55u);
  }

  {
    WriterReaderHarness harness;
    EXPECT_EQ(FDKaacEnc_encodeIcsInfo(LONG_WINDOW, KBD_WINDOW, 0, 17,
                                      &harness.writer, AC_ELD),
              6);

    HANDLE_FDK_BITSTREAM reader = harness.ResetReader();
    EXPECT_EQ(FDKreadBits(reader, 6), 17u);
  }
}

TEST(BitencHelpersTest, EncodesSectionDataWithLongAndShortEscapeValues) {
  {
    SECTION_DATA sectionData = {};
    sectionData.blockType = LONG_WINDOW;
    sectionData.noOfSections = 1;
    sectionData.huffsection[0].codeBook = CODE_BOOK_ESC_NO;
    sectionData.huffsection[0].sfbCnt = 40;
    WriterReaderHarness harness;

    const INT bits = FDKaacEnc_encodeSectionData(&sectionData, &harness.writer, 0);

    EXPECT_EQ(bits, 14);
    HANDLE_FDK_BITSTREAM reader = harness.ResetReader();
    EXPECT_EQ(FDKreadBits(reader, 4), static_cast<UINT>(CODE_BOOK_ESC_NO));
    EXPECT_EQ(FDKreadBits(reader, SECT_BITS_LONG), static_cast<UINT>(SECT_ESC_VAL_LONG));
    EXPECT_EQ(FDKreadBits(reader, SECT_BITS_LONG), 9u);
  }

  {
    SECTION_DATA sectionData = {};
    sectionData.blockType = SHORT_WINDOW;
    sectionData.noOfSections = 1;
    sectionData.huffsection[0].codeBook = CODE_BOOK_5_NO;
    sectionData.huffsection[0].sfbCnt = 8;
    WriterReaderHarness harness;

    const INT bits = FDKaacEnc_encodeSectionData(&sectionData, &harness.writer, 0);

    EXPECT_EQ(bits, 10);
    HANDLE_FDK_BITSTREAM reader = harness.ResetReader();
    EXPECT_EQ(FDKreadBits(reader, 4), static_cast<UINT>(CODE_BOOK_5_NO));
    EXPECT_EQ(FDKreadBits(reader, SECT_BITS_SHORT), static_cast<UINT>(SECT_ESC_VAL_SHORT));
    EXPECT_EQ(FDKreadBits(reader, SECT_BITS_SHORT), 1u);
  }
}

TEST(BitencHelpersTest, ReturnsZeroSectionBitsWithoutBitstream) {
  SECTION_DATA sectionData = {};
  sectionData.blockType = LONG_WINDOW;
  sectionData.noOfSections = 1;
  sectionData.huffsection[0].codeBook = CODE_BOOK_1_NO;
  sectionData.huffsection[0].sfbCnt = 3;

  EXPECT_EQ(FDKaacEnc_encodeSectionData(&sectionData, nullptr, 0), 0);
}

TEST(BitencHelpersTest, PadsToNextByteBoundaryWithZeroBits) {
  WriterReaderHarness harness;
  ASSERT_EQ(FDKwriteBits(&harness.writer, 0x1Fu, 5), 5u);

  FDKaacEnc_ByteAlignment(&harness.writer, 3);

  EXPECT_EQ(FDKgetValidBits(&harness.writer), 8u);
  HANDLE_FDK_BITSTREAM reader = harness.ResetReader();
  EXPECT_EQ(FDKreadBits(reader, 8), 0xF8u);
}

TEST(BitencHelpersTest, EncodesScaleFactorDataForIsPnsAndScalefactorSections) {
  SECTION_DATA sectionData = MakeSectionData();
  std::array<UINT, 8> maxValueInSfb = {0, 0, 0, 0, 0, 0, 1, 1};
  std::array<INT, 8> scalefac = {100, 100, 100, 100, 100, 100, 99, 101};
  std::array<INT, 8> noiseNrg = {};
  std::array<INT, 8> isScale = {};
  WriterReaderHarness harness;
  noiseNrg[3] = -49;
  noiseNrg[4] = -50;
  isScale[1] = 1;
  isScale[2] = 0;

  const INT bits = FDKaacEnc_encodeScaleFactorData(
      maxValueInSfb.data(), &sectionData, scalefac.data(), &harness.writer,
      noiseNrg.data(), isScale.data(), 100);

  EXPECT_GT(bits, PNS_PCM_BITS);
  EXPECT_EQ(FDKgetValidBits(&harness.writer), static_cast<UINT>(bits));
  EXPECT_EQ(FDKaacEnc_encodeScaleFactorData(maxValueInSfb.data(), &sectionData,
                                            scalefac.data(), nullptr,
                                            noiseNrg.data(), isScale.data(),
                                            100),
            0);
}

TEST(BitencHelpersTest, EncodesMsInfoMasksAndCountsNullBitstream) {
  std::array<INT, 4> jsFlags = {MS_ON, 0, MS_ON, 0};
  WriterReaderHarness someHarness;
  WriterReaderHarness noneHarness;
  WriterReaderHarness allHarness;

  EXPECT_EQ(FDKaacEnc_encodeMSInfo(4, 2, 2, MS_SOME, jsFlags.data(),
                                   &someHarness.writer),
            6);
  EXPECT_EQ(FDKgetValidBits(&someHarness.writer), 6u);
  EXPECT_EQ(FDKaacEnc_encodeMSInfo(4, 2, 2, MS_SOME, jsFlags.data(), nullptr),
            6);

  EXPECT_EQ(FDKaacEnc_encodeMSInfo(4, 2, 2, MS_NONE, jsFlags.data(),
                                   &noneHarness.writer),
            2);
  EXPECT_EQ(FDKaacEnc_encodeMSInfo(4, 2, 2, MS_ALL, jsFlags.data(),
                                   &allHarness.writer),
            2);
}

TEST(BitencHelpersTest, EncodesTnsPresenceForEmptyAndActiveWindows) {
  TNS_INFO tnsInfo = {};
  WriterReaderHarness emptyHarness;
  WriterReaderHarness activeHarness;

  EXPECT_EQ(FDKaacEnc_encodeTnsDataPresent(&tnsInfo, LONG_WINDOW,
                                           &emptyHarness.writer),
            1);
  EXPECT_EQ(FDKgetValidBits(&emptyHarness.writer), 1u);

  tnsInfo.numOfFilters[1] = 1;
  EXPECT_EQ(FDKaacEnc_encodeTnsDataPresent(&tnsInfo, SHORT_WINDOW,
                                           &activeHarness.writer),
            1);
  EXPECT_EQ(FDKgetValidBits(&activeHarness.writer), 1u);
  EXPECT_EQ(FDKaacEnc_encodeTnsDataPresent(nullptr, LONG_WINDOW, nullptr), 1);
}

TEST(BitencHelpersTest, EncodesTnsDataForLongAndShortCoefficientWidths) {
  TNS_INFO longInfo = {};
  longInfo.numOfFilters[0] = 1;
  longInfo.coefRes[0] = 4;
  longInfo.length[0][0] = 16;
  longInfo.order[0][0] = 2;
  longInfo.direction[0][0] = 1;
  longInfo.coef[0][0][0] = 4;
  longInfo.coef[0][0][1] = -1;
  WriterReaderHarness longHarness;

  const INT longBits =
      FDKaacEnc_encodeTnsData(&longInfo, LONG_WINDOW, &longHarness.writer);
  EXPECT_GT(longBits, 0);
  EXPECT_EQ(FDKgetValidBits(&longHarness.writer), static_cast<UINT>(longBits));
  EXPECT_EQ(FDKaacEnc_encodeTnsData(&longInfo, LONG_WINDOW, nullptr), longBits);

  TNS_INFO shortInfo = {};
  shortInfo.numOfFilters[0] = 1;
  shortInfo.coefRes[0] = 3;
  shortInfo.length[0][0] = 5;
  shortInfo.order[0][0] = 2;
  shortInfo.coef[0][0][0] = 2;
  shortInfo.coef[0][0][1] = -1;
  WriterReaderHarness shortHarness;

  const INT shortBits =
      FDKaacEnc_encodeTnsData(&shortInfo, SHORT_WINDOW, &shortHarness.writer);
  EXPECT_GT(shortBits, 0);
  EXPECT_EQ(FDKgetValidBits(&shortHarness.writer),
            static_cast<UINT>(shortBits));
  EXPECT_EQ(FDKaacEnc_encodeTnsData(nullptr, SHORT_WINDOW, nullptr), 0);
}

TEST(BitencHelpersTest, EncodesGainControlAndPulseFlags) {
  WriterReaderHarness harness;

  EXPECT_EQ(FDKaacEnc_encodeGainControlData(&harness.writer), 1);
  EXPECT_EQ(FDKaacEnc_encodePulseData(&harness.writer), 1);
  EXPECT_EQ(FDKgetValidBits(&harness.writer), 2u);
  EXPECT_EQ(FDKaacEnc_encodeGainControlData(nullptr), 1);
  EXPECT_EQ(FDKaacEnc_encodePulseData(nullptr), 1);
}

TEST(BitencHelpersTest, EncodesExtensionPayloadVariants) {
  std::array<UCHAR, 520> payload = {};
  payload[0] = 0xAB;
  payload[1] = 0xCD;
  payload[2] = 0xEF;
  WriterReaderHarness ldsacHarness;
  WriterReaderHarness fillHarness;

  const INT ldsacBits = FDKaacEnc_writeExtensionPayload(
      &ldsacHarness.writer, EXT_LDSAC_DATA, payload.data(), 12);
  EXPECT_GT(ldsacBits, 0);
  EXPECT_EQ(FDKgetValidBits(&ldsacHarness.writer),
            static_cast<UINT>(ldsacBits));

  const INT fillBits = FDKaacEnc_writeExtensionPayload(
      &fillHarness.writer, EXT_FILL_DATA, payload.data(), 24);
  EXPECT_GT(fillBits, 0);
  EXPECT_EQ(FDKgetValidBits(&fillHarness.writer), static_cast<UINT>(fillBits));

  EXPECT_GT(FDKaacEnc_writeExtensionPayload(nullptr, EXT_DATA_ELEMENT,
                                            payload.data(), 260 * 8),
            260 * 8);
  EXPECT_EQ(FDKaacEnc_writeExtensionPayload(nullptr, EXT_SBR_DATA,
                                            payload.data(), 3),
            0);
}

}  // namespace
