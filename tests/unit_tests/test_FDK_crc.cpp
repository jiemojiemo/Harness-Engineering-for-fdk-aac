#include <array>

#include <gtest/gtest.h>

#include "FDK_crc.h"

namespace {

struct BitstreamHarness {
  std::array<UCHAR, 16> buffer = {};
  FDK_BITSTREAM writer = {};
  FDK_BITSTREAM reader = {};

  BitstreamHarness() {
    FDKinitBitStream(&writer, buffer.data(), buffer.size(), 0, BS_WRITER);
  }

  void Write(UINT value, UINT nBits) { FDKwriteBits(&writer, value, nBits); }

  HANDLE_FDK_BITSTREAM ResetReader() {
    FDKinitBitStream(&reader, buffer.data(), buffer.size(),
                     FDKgetValidBits(&writer), BS_READER);
    return &reader;
  }
};

}  // namespace

TEST(FDKcrcInitTest, SelectsLookupTableForKnownSixteenBitPolynomial) {
  FDK_CRCINFO crc = {};

  FDKcrcInit(&crc, 0x1021, 0xFFFF, 16);

  EXPECT_NE(crc.pCrcLookup, nullptr);
  EXPECT_EQ(crc.crcMask, 0x8000);
  EXPECT_EQ(crc.crcValue, 0xFFFF);
}

TEST(FDKcrcInitTest, SelectsAlternateLookupTableForPolynomialEightZeroTwoOne) {
  FDK_CRCINFO crc = {};

  FDKcrcInit(&crc, 0x8021, 0xFFFF, 16);

  EXPECT_NE(crc.pCrcLookup, nullptr);
  EXPECT_EQ(crc.crcMask, 0x8000);
}

TEST(FDKcrcInitTest, LeavesLookupTableUnsetForUnsupportedPolynomial) {
  FDK_CRCINFO crc = {};

  FDKcrcInit(&crc, 0x001d, 0x00, 8);

  EXPECT_EQ(crc.pCrcLookup, nullptr);
  EXPECT_EQ(crc.crcMask, 0x80);
  EXPECT_EQ(crc.crcValue, 0x00);
}

TEST(FDKcrcInitTest, LeavesLookupTableUnsetForUnsupportedSixteenBitPolynomial) {
  FDK_CRCINFO crc = {};

  FDKcrcInit(&crc, 0x001d, 0xFFFF, 16);

  EXPECT_EQ(crc.pCrcLookup, nullptr);
  EXPECT_EQ(crc.crcMask, 0x8000);
}

TEST(FDKcrcInitTest, LeavesLookupTableUnsetForUnknownSixteenBitPolynomial) {
  FDK_CRCINFO crc = {};

  FDKcrcInit(&crc, 0x1234, 0xAAAA, 16);

  EXPECT_EQ(crc.pCrcLookup, nullptr);
  EXPECT_EQ(crc.crcMask, 0x8000);
  EXPECT_EQ(crc.crcValue, 0xAAAA);
}

TEST(FDKcrcInitTest, UsesZeroMaskWhenCrcLengthIsZero) {
  FDK_CRCINFO crc = {};

  FDKcrcInit(&crc, 0x1021, 0xBEEF, 0);

  EXPECT_EQ(crc.crcMask, 0);
  EXPECT_EQ(crc.crcValue, 0xBEEF);
}

TEST(FDKcrcResetTest, ClearsActiveRegionsAndResetsRegionIndices) {
  BitstreamHarness harness;
  FDK_CRCINFO crc = {};
  FDKcrcInit(&crc, 0x1021, 0xFFFF, 16);

  int first = FDKcrcStartReg(&crc, &harness.writer, 0);
  int second = FDKcrcStartReg(&crc, &harness.writer, 0);

  ASSERT_EQ(first, 0);
  ASSERT_EQ(second, 1);
  ASSERT_EQ(crc.regStart, 2U);
  ASSERT_EQ(crc.crcRegData[first].isActive, 1);
  ASSERT_EQ(crc.crcRegData[second].isActive, 1);

  FDKcrcReset(&crc);

  EXPECT_EQ(crc.crcValue, crc.startValue);
  EXPECT_EQ(crc.regStart, 0U);
  EXPECT_EQ(crc.regStop, 0U);
  EXPECT_EQ(crc.crcRegData[first].isActive, 0);
  EXPECT_EQ(crc.crcRegData[second].isActive, 0);
}

TEST(FDKcrcEndRegWriterTest, ZeroPadsFixedLengthRegionsWhenBitsRunShort) {
  BitstreamHarness harness;
  FDK_CRCINFO crc = {};
  FDKcrcInit(&crc, 0x1021, 0xFFFF, 16);
  int reg = FDKcrcStartReg(&crc, &harness.writer, 16);
  harness.Write(0xAB, 8);

  ASSERT_EQ(FDKcrcEndReg(&crc, &harness.writer, reg), 0);

  EXPECT_EQ(FDKcrcGetCRC(&crc), 0xDC8B);
  EXPECT_EQ(crc.crcRegData[reg].bitBufCntBits, 8);
  EXPECT_EQ(crc.regStop, 1U);
}

TEST(FDKcrcEndRegWriterTest, ProcessesRemainingZeroBytesThroughLookupTable) {
  BitstreamHarness harness;
  FDK_CRCINFO crc = {};
  FDKcrcInit(&crc, 0x1021, 0xFFFF, 16);
  int reg = FDKcrcStartReg(&crc, &harness.writer, 24);

  ASSERT_EQ(FDKcrcEndReg(&crc, &harness.writer, reg), 0);

  EXPECT_EQ(FDKcrcGetCRC(&crc), 0xCC9C);
  EXPECT_EQ(crc.crcRegData[reg].bitBufCntBits, 0);
}

TEST(FDKcrcEndRegWriterTest, UsesObservedBitCountForDynamicRegions) {
  BitstreamHarness harness;
  FDK_CRCINFO crc = {};
  FDKcrcInit(&crc, 0x8005, 0xFFFF, 16);
  int reg = FDKcrcStartReg(&crc, &harness.writer, 0);
  harness.Write(0x2A, 6);

  ASSERT_EQ(FDKcrcEndReg(&crc, &harness.writer, reg), 0);

  EXPECT_EQ(FDKcrcGetCRC(&crc), 0x7FBD);
  EXPECT_EQ(crc.crcRegData[reg].maxBits, 6);
}

TEST(FDKcrcEndRegReaderTest, CalculatesLookupBasedCrcFromConsumedBits) {
  BitstreamHarness harness;
  harness.Write(0xABC, 12);
  FDK_CRCINFO crc = {};
  FDKcrcInit(&crc, 0x1021, 0xFFFF, 16);
  HANDLE_FDK_BITSTREAM reader = harness.ResetReader();
  int reg = FDKcrcStartReg(&crc, reader, 12);
  EXPECT_EQ(FDKreadBits(reader, 12), 0xABCU);

  ASSERT_EQ(FDKcrcEndReg(&crc, reader, reg), 0);

  EXPECT_EQ(FDKcrcGetCRC(&crc), 0x7752);
  EXPECT_EQ(FDKgetValidBits(reader), 0U);
}

TEST(FDKcrcEndRegReaderTest, SkipsZeroPaddingForNegativeRegionLength) {
  BitstreamHarness harness;
  harness.Write(0xD5, 8);
  FDK_CRCINFO crc = {};
  FDKcrcInit(&crc, 0x8005, 0xFFFF, 16);
  HANDLE_FDK_BITSTREAM reader = harness.ResetReader();
  int reg = FDKcrcStartReg(&crc, reader, -16);
  EXPECT_EQ(FDKreadBits(reader, 8), 0xD5U);

  ASSERT_EQ(FDKcrcEndReg(&crc, reader, reg), 0);

  EXPECT_EQ(FDKcrcGetCRC(&crc), 0x7E01);
  EXPECT_EQ(crc.crcRegData[reg].maxBits, -16);
}

TEST(FDKcrcEndRegWriterTest, FallsBackToBitwiseCrcWhenLookupTableIsUnavailable) {
  BitstreamHarness harness;
  FDK_CRCINFO crc = {};
  FDKcrcInit(&crc, 0x001d, 0x00, 8);
  int reg = FDKcrcStartReg(&crc, &harness.writer, 7);
  harness.Write(0x5, 3);

  ASSERT_EQ(FDKcrcEndReg(&crc, &harness.writer, reg), 0);

  EXPECT_EQ(FDKcrcGetCRC(&crc), 0xDE);
}
