#include <array>

#include <gtest/gtest.h>

#include "FDK_bitstream.h"

namespace {

struct WriterReaderHarness {
  std::array<UCHAR, 16> buffer = {};
  FDK_BITSTREAM writer = {};
  FDK_BITSTREAM reader = {};

  WriterReaderHarness() {
    FDKinitBitStream(&writer, buffer.data(), buffer.size(), 0, BS_WRITER);
  }

  HANDLE_FDK_BITSTREAM ResetReader(UINT validBits) {
    FDKinitBitStream(&reader, buffer.data(), buffer.size(), validBits,
                     BS_READER);
    return &reader;
  }

  HANDLE_FDK_BITSTREAM ResetReaderFromWriter() {
    return ResetReader(FDKgetValidBits(&writer));
  }
};

TEST(FDKBitstreamLifecycleTest, CreatesAndDeletesBitstreamWithConfiguredMode) {
  std::array<UCHAR, 8> buffer = {};

  HANDLE_FDK_BITSTREAM bitstream =
      FDKcreateBitStream(buffer.data(), buffer.size(), BS_WRITER);

  ASSERT_NE(bitstream, nullptr);
  EXPECT_EQ(bitstream->CacheWord, 0U);
  EXPECT_EQ(bitstream->BitsInCache, 0U);
  EXPECT_EQ(bitstream->ConfigCache, BS_WRITER);
  EXPECT_EQ(FDK_getValidBits(&bitstream->hBitBuf), 0U);

  FDKdeleteBitStream(bitstream);
}

TEST(FDKreadBitsTest, ReadsFullWordWhenRequestMatchesCacheRefillWidth) {
  std::array<UCHAR, 4> buffer = {0x12, 0x34, 0x56, 0x78};
  FDK_BITSTREAM reader = {};
  FDKinitBitStream(&reader, buffer.data(), buffer.size(), 32, BS_READER);

  EXPECT_EQ(FDKreadBits(&reader, 32), 0x12345678U);
  EXPECT_EQ(reader.BitsInCache, 0U);
}

TEST(FDKreadBitTest, ReadsMostSignificantBitAfterFillingEmptyCache) {
  std::array<UCHAR, 4> buffer = {0x80, 0x00, 0x00, 0x00};
  FDK_BITSTREAM reader = {};
  FDKinitBitStream(&reader, buffer.data(), buffer.size(), 32, BS_READER);

  EXPECT_EQ(FDKreadBit(&reader), 1U);
  EXPECT_EQ(reader.BitsInCache, 31U);
}

TEST(FDKreadBitsBwdTest, ReturnsBitsFromExistingCacheWithoutRefill) {
  std::array<UCHAR, 4> buffer = {};
  FDK_BITSTREAM reader = {};
  FDKinitBitStream(&reader, buffer.data(), buffer.size(), 0, BS_READER);
  reader.CacheWord = 0x16U;
  reader.BitsInCache = 5;

  EXPECT_EQ(FDKreadBitsBwd(&reader, 3), 0x5U);
  EXPECT_EQ(reader.BitsInCache, 2U);
}

TEST(FDKEscapedValueTest, ReadsSmallValueWithoutUsingEscapeFields) {
  WriterReaderHarness harness;
  ASSERT_EQ(FDKwriteEscapedValue(&harness.writer, 2, 2, 3, 4), 2U);

  HANDLE_FDK_BITSTREAM reader = harness.ResetReaderFromWriter();

  EXPECT_EQ(escapedValue(reader, 2, 3, 4), 2U);
}

TEST(FDKEscapedValueTest, ReadsMediumValueFromSecondEscapeField) {
  WriterReaderHarness harness;
  ASSERT_EQ(FDKwriteEscapedValue(&harness.writer, 5, 2, 3, 4), 5U);

  HANDLE_FDK_BITSTREAM reader = harness.ResetReaderFromWriter();

  EXPECT_EQ(escapedValue(reader, 2, 3, 4), 5U);
}

TEST(FDKEscapedValueTest, ReadsLargeValueAfterConsumingAllEscapeFields) {
  WriterReaderHarness harness;
  ASSERT_EQ(FDKwriteEscapedValue(&harness.writer, 15, 2, 3, 4), 9U);

  HANDLE_FDK_BITSTREAM reader = harness.ResetReaderFromWriter();

  EXPECT_EQ(escapedValue(reader, 2, 3, 4), 15U);
}

TEST(FDKgetBitsTest, ReadsFromUnderlyingBitBufferWhenCacheIsSynchronized) {
  std::array<UCHAR, 4> buffer = {0xAB, 0xC0, 0x00, 0x00};
  FDK_BITSTREAM reader = {};
  FDKinitBitStream(&reader, buffer.data(), buffer.size(), 12, BS_READER);

  EXPECT_EQ(FDKgetBits(&reader, 8), 0xABU);
  EXPECT_EQ(FDK_getValidBits(&reader.hBitBuf), 4U);
}

TEST(FDKwriteBitsTest, ReturnsRequestedWidthWhenHandleIsNull) {
  EXPECT_EQ(FDKwriteBits(nullptr, 0xAU, 4), 4U);
}

TEST(FDKwriteBitsTest, WritesExactFullWordWithoutLeftShiftingByThirtyTwoBits) {
  WriterReaderHarness harness;
  ASSERT_EQ(FDKwriteBits(&harness.writer, 0x89ABCDEFU, 32), 32U);

  HANDLE_FDK_BITSTREAM reader = harness.ResetReaderFromWriter();

  EXPECT_EQ(FDKreadBits(reader, 32), 0x89ABCDEFU);
  EXPECT_EQ(harness.writer.BitsInCache, 0U);
}

TEST(FDKwriteBitsTest, FlushesFullCacheAndKeepsRemainingBitsForLaterSync) {
  WriterReaderHarness harness;
  ASSERT_EQ(FDKwriteBits(&harness.writer, 0x0ABCDEF0U, 28), 28U);
  ASSERT_EQ(FDKwriteBits(&harness.writer, 0x5AU, 8), 8U);

  HANDLE_FDK_BITSTREAM reader = harness.ResetReaderFromWriter();

  EXPECT_EQ(FDKreadBits(reader, 28), 0x0ABCDEF0U);
  EXPECT_EQ(FDKreadBits(reader, 8), 0x5AU);
}

TEST(FDKwriteBitsBwdTest, FlushesCachedBitsWhenBackwardWriteExceedsCacheWidth) {
  std::array<UCHAR, 8> buffer = {};
  FDK_BITSTREAM writer = {};
  FDKinitBitStream(&writer, buffer.data(), buffer.size(), 64, BS_WRITER);

  ASSERT_EQ(FDKwriteBitsBwd(&writer, 0xABCDEU, 20), 20U);
  ASSERT_EQ(FDKwriteBitsBwd(&writer, 0xFEDCBU, 20), 20U);

  EXPECT_EQ(writer.BitsInCache, 20U);
  EXPECT_EQ(FDK_getValidBits(&writer.hBitBuf), 44U);

  FDKsyncCacheBwd(&writer);

  EXPECT_EQ(writer.BitsInCache, 0U);
  EXPECT_EQ(FDK_getValidBits(&writer.hBitBuf), 24U);
}

TEST(FDKsyncCacheTest, PushesUnreadReaderCacheBackIntoBitBuffer) {
  std::array<UCHAR, 4> buffer = {0xF0, 0x0F, 0x00, 0x00};
  FDK_BITSTREAM reader = {};
  FDKinitBitStream(&reader, buffer.data(), buffer.size(), 32, BS_READER);

  EXPECT_EQ(FDKreadBits(&reader, 4), 0xFU);
  ASSERT_EQ(reader.BitsInCache, 28U);

  FDKsyncCache(&reader);

  EXPECT_EQ(reader.BitsInCache, 0U);
  EXPECT_EQ(reader.CacheWord, 0U);
  EXPECT_EQ(FDK_getValidBits(&reader.hBitBuf), 28U);
}

TEST(FDKsyncCacheTest, FlushesWriterCacheIntoBitBuffer) {
  WriterReaderHarness harness;
  ASSERT_EQ(FDKwriteBits(&harness.writer, 0x15U, 5), 5U);
  ASSERT_EQ(FDK_getValidBits(&harness.writer.hBitBuf), 0U);

  FDKsyncCache(&harness.writer);

  EXPECT_EQ(harness.writer.BitsInCache, 0U);
  EXPECT_EQ(harness.writer.CacheWord, 0U);
  EXPECT_EQ(FDK_getValidBits(&harness.writer.hBitBuf), 5U);
}

TEST(FDKsyncCacheBwdTest, AdvancesReaderPositionByCachedBackwardBits) {
  std::array<UCHAR, 8> buffer = {};
  FDK_BITSTREAM reader = {};
  FDKinitBitStream(&reader, buffer.data(), buffer.size(), 16, BS_READER);
  reader.BitsInCache = 3;
  reader.CacheWord = 0x7U;

  FDKsyncCacheBwd(&reader);

  EXPECT_EQ(reader.BitsInCache, 0U);
  EXPECT_EQ(reader.CacheWord, 0U);
  EXPECT_EQ(reader.hBitBuf.BitNdx, 3U);
  EXPECT_EQ(FDK_getValidBits(&reader.hBitBuf), 13U);
}

TEST(FDKbyteAlignTest, DiscardsReaderBitsUntilNextByteBoundary) {
  std::array<UCHAR, 4> buffer = {0xAB, 0xC0, 0x00, 0x00};
  FDK_BITSTREAM reader = {};
  FDKinitBitStream(&reader, buffer.data(), buffer.size(), 12, BS_READER);

  FDKbyteAlign(&reader, 0);

  EXPECT_EQ(FDK_getValidBits(&reader.hBitBuf), 8U);
  EXPECT_EQ(FDKgetBits(&reader, 8), 0xBCU);
}

TEST(FDKbyteAlignTest, PadsWriterBitsWithZerosUntilNextByteBoundary) {
  WriterReaderHarness harness;
  ASSERT_EQ(FDKwriteBits(&harness.writer, 0x15U, 5), 5U);

  FDKbyteAlign(&harness.writer, 0);

  HANDLE_FDK_BITSTREAM reader = harness.ResetReaderFromWriter();

  EXPECT_EQ(FDKgetValidBits(&harness.writer), 8U);
  EXPECT_EQ(FDKreadBits(reader, 8), 0xA8U);
}

TEST(FDKpushBackCacheTest, IncreasesCachedBitCount) {
  std::array<UCHAR, 4> buffer = {};
  FDK_BITSTREAM reader = {};
  FDKinitBitStream(&reader, buffer.data(), buffer.size(), 0, BS_READER);

  FDKpushBackCache(&reader, 3);

  EXPECT_EQ(reader.BitsInCache, 3U);
}

TEST(FDKpushBackTest, UsesReaderCachePathWhenUnreadBitsStillFitInCache) {
  std::array<UCHAR, 4> buffer = {0xF0, 0x0F, 0x00, 0x00};
  FDK_BITSTREAM reader = {};
  FDKinitBitStream(&reader, buffer.data(), buffer.size(), 32, BS_READER);
  EXPECT_EQ(FDKreadBits(&reader, 4), 0xFU);

  FDKpushBack(&reader, 2);

  EXPECT_EQ(reader.BitsInCache, 0U);
  EXPECT_EQ(FDK_getValidBits(&reader.hBitBuf), 30U);
}

TEST(FDKpushBackTest, FallsBackToBitBufferWhenStreamIsNotAReader) {
  std::array<UCHAR, 8> buffer = {};
  FDK_BITSTREAM writer = {};
  FDKinitBitStream(&writer, buffer.data(), buffer.size(), 16, BS_WRITER);

  FDKpushBack(&writer, 3);

  EXPECT_EQ(FDK_getValidBits(&writer.hBitBuf), 13U);
}

TEST(FDKpushForTest, ConsumesBitsFromReaderCacheWithoutTouchingBitBuffer) {
  std::array<UCHAR, 4> buffer = {};
  FDK_BITSTREAM reader = {};
  FDKinitBitStream(&reader, buffer.data(), buffer.size(), 8, BS_READER);
  reader.BitsInCache = 5;

  FDKpushFor(&reader, 3);

  EXPECT_EQ(reader.BitsInCache, 2U);
  EXPECT_EQ(FDK_getValidBits(&reader.hBitBuf), 8U);
}

TEST(FDKpushForTest, UsesBitBufferPathWhenStreamIsNotAReader) {
  std::array<UCHAR, 8> buffer = {};
  FDK_BITSTREAM writer = {};
  FDKinitBitStream(&writer, buffer.data(), buffer.size(), 16, BS_WRITER);

  FDKpushFor(&writer, 3);

  EXPECT_EQ(writer.BitsInCache, 0U);
  EXPECT_EQ(writer.hBitBuf.BitNdx, 3U);
  EXPECT_EQ(FDK_getValidBits(&writer.hBitBuf), 19U);
}

TEST(FDKpushBiDirectionalTest, UsesPushForForPositiveOffsets) {
  std::array<UCHAR, 4> buffer = {};
  FDK_BITSTREAM reader = {};
  FDKinitBitStream(&reader, buffer.data(), buffer.size(), 8, BS_READER);
  reader.BitsInCache = 5;

  FDKpushBiDirectional(&reader, 2);

  EXPECT_EQ(reader.BitsInCache, 3U);
}

TEST(FDKpushBiDirectionalTest, UsesPushBackForNegativeOffsets) {
  std::array<UCHAR, 4> buffer = {0xF0, 0x0F, 0x00, 0x00};
  FDK_BITSTREAM reader = {};
  FDKinitBitStream(&reader, buffer.data(), buffer.size(), 32, BS_READER);
  EXPECT_EQ(FDKreadBits(&reader, 4), 0xFU);

  FDKpushBiDirectional(&reader, -2);

  EXPECT_EQ(FDK_getValidBits(&reader.hBitBuf), 30U);
}

TEST(FDKgetFreeBitsTest, ReportsUnusedCapacityFromUnderlyingBitBuffer) {
  WriterReaderHarness harness;
  ASSERT_EQ(FDKwriteBits(&harness.writer, 0xBEEFU, 16), 16U);

  EXPECT_EQ(FDKgetValidBits(&harness.writer), 16U);
  EXPECT_EQ(FDKgetFreeBits(&harness.writer), 112);
}

TEST(FDKfeedBufferTest, CopiesInputBytesIntoBitBufferAndConsumesByteCount) {
  std::array<UCHAR, 8> buffer = {};
  const std::array<UCHAR, 2> input = {0x12, 0x34};
  UINT bytesValid = 2;
  FDK_BITSTREAM reader = {};
  FDKinitBitStream(&reader, buffer.data(), buffer.size(), 0, BS_READER);

  FDKfeedBuffer(&reader, input.data(), input.size(), &bytesValid);

  EXPECT_EQ(bytesValid, 0U);
  EXPECT_EQ(FDK_getValidBits(&reader.hBitBuf), 16U);
  EXPECT_EQ(FDKgetBits(&reader, 8), 0x12U);
  EXPECT_EQ(FDKgetBits(&reader, 8), 0x34U);
}

TEST(FDKcopyBufferTest, CopiesAvailableBytesFromSourceStream) {
  std::array<UCHAR, 8> sourceBuffer = {0xAA, 0x55};
  std::array<UCHAR, 8> destinationBuffer = {};
  UINT bytesValid = 2;
  FDK_BITSTREAM source = {};
  FDK_BITSTREAM destination = {};
  FDKinitBitStream(&source, sourceBuffer.data(), sourceBuffer.size(), 16,
                   BS_READER);
  FDKinitBitStream(&destination, destinationBuffer.data(),
                   destinationBuffer.size(), 0, BS_READER);

  FDKcopyBuffer(&destination, &source, &bytesValid);

  EXPECT_EQ(bytesValid, 0U);
  EXPECT_EQ(FDK_getValidBits(&destination.hBitBuf), 16U);
  EXPECT_EQ(FDKgetBits(&destination, 8), 0xAAU);
  EXPECT_EQ(FDKgetBits(&destination, 8), 0x55U);
}

TEST(FDKfetchBufferTest, ExtractsWholeBytesFromWriterBitBuffer) {
  WriterReaderHarness harness;
  std::array<UCHAR, 2> output = {};
  UINT writeBytes = output.size();
  ASSERT_EQ(FDKwriteBits(&harness.writer, 0xBEEFU, 16), 16U);

  FDKfetchBuffer(&harness.writer, output.data(), &writeBytes);

  EXPECT_EQ(writeBytes, 2U);
  EXPECT_EQ(output[0], 0xBEU);
  EXPECT_EQ(output[1], 0xEFU);
  EXPECT_EQ(FDK_getValidBits(&harness.writer.hBitBuf), 0U);
}

}  // namespace
