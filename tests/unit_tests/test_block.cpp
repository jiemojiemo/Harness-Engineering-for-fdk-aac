#include <gtest/gtest.h>

#include "block.h"

namespace {

FDK_BITSTREAM MakeBitstream(UCHAR *buffer, UINT validBits) {
  FDK_BITSTREAM bitstream;
  FDKinitBitStream(&bitstream, buffer, 1, validBits);
  return bitstream;
}

USHORT Leaf(UINT value) { return static_cast<USHORT>((value << 2) | 1); }

USHORT LeafWithPushback(UINT value) {
  return static_cast<USHORT>((value << 2) | 3);
}

USHORT NextIndex(UINT index) { return static_cast<USHORT>(index << 2); }

}  // namespace

TEST(GetScaleFromValueTest, ReturnsZeroForZeroValue) {
  EXPECT_EQ(GetScaleFromValue(0, 0), 0);
}

TEST(GetScaleFromValueTest, ReturnsScaleForNonZeroValue) {
  const int scale = GetScaleFromValue(FL2FXCONST_DBL(0.5), 0);

  EXPECT_NE(scale, 0);
}

TEST(CBlockDecodeHuffmanWordTest, DecodesLeafFromRootTable) {
  USHORT codeBook[][HuffmanEntries] = {
      {Leaf(7), Leaf(0), Leaf(0), Leaf(0)},
  };
  CodeBookDescription description = {codeBook, 1, 0, 0};
  UCHAR buffer[] = {0x00};
  FDK_BITSTREAM bitstream = MakeBitstream(buffer, 2);

  const int value = CBlock_DecodeHuffmanWord(&bitstream, &description);

  EXPECT_EQ(value, 7);
}

TEST(CBlockDecodeHuffmanWordTest, FollowsContinuationToNextTable) {
  USHORT codeBook[][HuffmanEntries] = {
      {NextIndex(1), Leaf(0), Leaf(0), Leaf(0)},
      {Leaf(0), Leaf(0), Leaf(5), Leaf(0)},
  };
  CodeBookDescription description = {codeBook, 1, 0, 0};
  UCHAR buffer[] = {0x20};
  FDK_BITSTREAM bitstream = MakeBitstream(buffer, 4);

  const int value = CBlock_DecodeHuffmanWord(&bitstream, &description);

  EXPECT_EQ(value, 5);
}

TEST(CBlockDecodeHuffmanWordTest, DecodesLeafThatPushesBackOneBit) {
  USHORT codeBook[][HuffmanEntries] = {
      {Leaf(0), LeafWithPushback(6), Leaf(0), Leaf(0)},
  };
  CodeBookDescription description = {codeBook, 1, 0, 0};
  UCHAR buffer[] = {0x40};
  FDK_BITSTREAM bitstream = MakeBitstream(buffer, 2);

  const int value = CBlock_DecodeHuffmanWord(&bitstream, &description);

  EXPECT_EQ(value, 6);
}

TEST(CBlockDecodeHuffmanWordCBTest, DecodesLeafFromRootTable) {
  USHORT codeBook[][HuffmanEntries] = {
      {Leaf(4), Leaf(0), Leaf(0), Leaf(0)},
  };
  UCHAR buffer[] = {0x00};
  FDK_BITSTREAM bitstream = MakeBitstream(buffer, 2);

  const int value = CBlock_DecodeHuffmanWordCB(&bitstream, codeBook);

  EXPECT_EQ(value, 4);
}

TEST(CBlockDecodeHuffmanWordCBTest, FollowsContinuationToNextTable) {
  USHORT codeBook[][HuffmanEntries] = {
      {NextIndex(1), Leaf(0), Leaf(0), Leaf(0)},
      {Leaf(0), Leaf(0), Leaf(9), Leaf(0)},
  };
  UCHAR buffer[] = {0x20};
  FDK_BITSTREAM bitstream = MakeBitstream(buffer, 4);

  const int value = CBlock_DecodeHuffmanWordCB(&bitstream, codeBook);

  EXPECT_EQ(value, 9);
}

TEST(CBlockDecodeHuffmanWordCBTest, DecodesLeafThatPushesBackOneBit) {
  USHORT codeBook[][HuffmanEntries] = {
      {Leaf(0), LeafWithPushback(3), Leaf(0), Leaf(0)},
  };
  UCHAR buffer[] = {0x40};
  FDK_BITSTREAM bitstream = MakeBitstream(buffer, 2);

  const int value = CBlock_DecodeHuffmanWordCB(&bitstream, codeBook);

  EXPECT_EQ(value, 3);
}
