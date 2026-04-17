#include <array>

#include <gtest/gtest.h>

#include "FDK_bitbuffer.h"

namespace {

TEST(FDKCreateBitBufferTest, InitializesStorageAndClearsExternalBuffer) {
  std::array<UCHAR, 8> buffer = {0xFF, 0xFF, 0xFF, 0xFF,
                                 0xFF, 0xFF, 0xFF, 0xFF};
  FDK_BITBUF storage = {};
  HANDLE_FDK_BITBUF handle = &storage;

  FDK_CreateBitBuffer(&handle, buffer.data(), buffer.size());

  EXPECT_EQ(handle->Buffer, buffer.data());
  EXPECT_EQ(handle->bufSize, buffer.size());
  EXPECT_EQ(handle->bufBits, 64U);
  EXPECT_EQ(handle->ValidBits, 0U);
  EXPECT_EQ(handle->BitNdx, 0U);
  EXPECT_EQ(buffer, (std::array<UCHAR, 8>{}));
}

TEST(FDKGetBwdTest, ReadsUnalignedLongValueAcrossPreviousByte) {
  std::array<UCHAR, 8> buffer = {0xFF, 0xFF, 0xFF, 0xFF,
                                 0xFF, 0xFF, 0xFF, 0xFF};
  FDK_BITBUF bitbuf = {};
  FDK_InitBitBuffer(&bitbuf, buffer.data(), buffer.size(), 0);
  bitbuf.BitNdx = 1;

  EXPECT_EQ(FDK_getBwd(&bitbuf, 25), 0x1FFFFFF);
  EXPECT_EQ(bitbuf.BitNdx, 40U);
  EXPECT_EQ(bitbuf.ValidBits, 25U);
}

TEST(FDKPutTest, LeavesStateUnchangedWhenNoBitsAreWritten) {
  std::array<UCHAR, 8> buffer = {};
  FDK_BITBUF bitbuf = {};
  FDK_InitBitBuffer(&bitbuf, buffer.data(), buffer.size(), 7);
  bitbuf.BitNdx = 3;

  FDK_put(&bitbuf, 0xFFFFFFFFU, 0);

  EXPECT_EQ(bitbuf.BitNdx, 3U);
  EXPECT_EQ(bitbuf.ValidBits, 7U);
  EXPECT_EQ(buffer, (std::array<UCHAR, 8>{}));
}

TEST(FDKPutTest, WritesBitsIntoFifthByteWhenWriteSpansPastThirtyTwoBits) {
  std::array<UCHAR, 8> buffer = {};
  FDK_BITBUF bitbuf = {};
  FDK_InitBitBuffer(&bitbuf, buffer.data(), buffer.size(), 4);
  bitbuf.BitNdx = 4;

  FDK_put(&bitbuf, 0x1FFFFFFFU, 29);

  EXPECT_EQ(bitbuf.BitNdx, 33U);
  EXPECT_EQ(bitbuf.ValidBits, 33U);

  FDK_BITBUF reader = {};
  FDK_InitBitBuffer(&reader, buffer.data(), buffer.size(), 33);

  EXPECT_EQ(FDK_get(&reader, 4), 0);
  EXPECT_EQ(FDK_get(&reader, 29), 0x1FFFFFFF);
}

TEST(FDKPutBwdTest, WritesBitsIntoExtraByteWhenBackwardWriteSpansPastWord) {
  std::array<UCHAR, 8> buffer = {};
  FDK_BITBUF bitbuf = {};
  FDK_InitBitBuffer(&bitbuf, buffer.data(), buffer.size(), 64);

  FDK_putBwd(&bitbuf, 0x3FFFFFFU, 26);

  EXPECT_EQ(bitbuf.BitNdx, 38U);
  EXPECT_EQ(bitbuf.ValidBits, 38U);
  EXPECT_NE(buffer[4], 0U);
  EXPECT_NE(static_cast<UINT>(buffer[5]) | static_cast<UINT>(buffer[6]) |
                static_cast<UINT>(buffer[7]) | static_cast<UINT>(buffer[0]),
            0U);
}

TEST(FDKCopyTest, CopiesBytesViaBitReadsWhenSourceIsNotByteAligned) {
  std::array<UCHAR, 8> sourceBuffer = {0xAB, 0xC0, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00};
  std::array<UCHAR, 8> destinationBuffer = {};
  UINT bytesValid = 1;
  FDK_BITBUF source = {};
  FDK_BITBUF destination = {};
  FDK_InitBitBuffer(&source, sourceBuffer.data(), sourceBuffer.size(), 12);
  FDK_InitBitBuffer(&destination, destinationBuffer.data(),
                    destinationBuffer.size(), 0);

  EXPECT_EQ(FDK_get(&source, 4), 0xAU);

  FDK_Copy(&destination, &source, &bytesValid);

  EXPECT_EQ(bytesValid, 0U);
  EXPECT_EQ(destination.ValidBits, 8U);
  EXPECT_EQ(destination.Buffer[0], 0xBCU);
  EXPECT_EQ(source.BitNdx, 12U);
  EXPECT_EQ(source.ValidBits, 0U);
}

}  // namespace
