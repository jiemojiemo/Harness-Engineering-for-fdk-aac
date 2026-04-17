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
  std::array<UCHAR, 32> buffer = {};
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

}  // namespace
