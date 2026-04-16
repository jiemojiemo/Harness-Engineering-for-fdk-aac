#include <gtest/gtest.h>

#include "huff_dec.h"

namespace {

int DecodeBits(UCHAR byte, UINT validBits) {
  FDK_BITSTREAM bitstream;
  UCHAR buffer[] = {byte};
  const SCHAR table[][2] = {
      {-64, 1},
      {-63, -62},
  };

  FDKinitBitStream(&bitstream, buffer, sizeof(buffer), validBits);

  return DecodeHuffmanCW(table, &bitstream);
}

}  // namespace

TEST(DecodeHuffmanCWTest, DecodesOneBitCodeword) {
  EXPECT_EQ(DecodeBits(0x00, 1), 0);
}

TEST(DecodeHuffmanCWTest, DecodesTwoBitCodeword) {
  EXPECT_EQ(DecodeBits(0x80, 2), 1);
}
