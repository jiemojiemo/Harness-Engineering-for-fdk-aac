#include <gtest/gtest.h>

#include "aacdec_hcr_bit.h"

namespace {

FDK_BITSTREAM MakeBitstream(UCHAR *buffer, UINT validBits) {
  FDK_BITSTREAM bitstream;
  FDKinitBitStream(&bitstream, buffer, 1, validBits);
  return bitstream;
}

}  // namespace

TEST(ToggleReadDirectionTest, ReturnsRightToLeftForLeftToRight) {
  EXPECT_EQ(ToggleReadDirection(FROM_LEFT_TO_RIGHT), FROM_RIGHT_TO_LEFT);
}

TEST(ToggleReadDirectionTest, ReturnsLeftToRightForRightToLeft) {
  EXPECT_EQ(ToggleReadDirection(FROM_RIGHT_TO_LEFT), FROM_LEFT_TO_RIGHT);
}

TEST(HcrGetABitFromBitstreamTest, ReadsLeftToRightFromCurrentAnchor) {
  UCHAR buffer[] = {0x80};
  FDK_BITSTREAM bitstream = MakeBitstream(buffer, 1);
  INT leftStart = 0;
  INT rightStart = 0;

  const UINT bit = HcrGetABitFromBitstream(&bitstream, 1, &leftStart,
                                           &rightStart, FROM_LEFT_TO_RIGHT);

  EXPECT_EQ(bit, 1U);
  EXPECT_EQ(leftStart, 1);
  EXPECT_EQ(rightStart, 0);
}

TEST(HcrGetABitFromBitstreamTest, ReadsLeftToRightAfterApplyingOffset) {
  UCHAR buffer[] = {0x40};
  FDK_BITSTREAM bitstream = MakeBitstream(buffer, 2);
  INT leftStart = 0;
  INT rightStart = 0;

  const UINT bit = HcrGetABitFromBitstream(&bitstream, 1, &leftStart,
                                           &rightStart, FROM_LEFT_TO_RIGHT);

  EXPECT_EQ(bit, 1U);
  EXPECT_EQ(leftStart, 1);
  EXPECT_EQ(rightStart, 0);
}

TEST(HcrGetABitFromBitstreamTest, ReadsRightToLeftFromCurrentAnchor) {
  UCHAR buffer[] = {0x00};
  FDK_BITSTREAM bitstream = MakeBitstream(buffer, 1);
  INT leftStart = 0;
  INT rightStart = 0;

  const UINT bit = HcrGetABitFromBitstream(&bitstream, 1, &leftStart,
                                           &rightStart, FROM_RIGHT_TO_LEFT);

  EXPECT_EQ(bit, 0U);
  EXPECT_EQ(leftStart, 0);
  EXPECT_EQ(rightStart, -1);
}

TEST(HcrGetABitFromBitstreamTest, ReadsRightToLeftAfterApplyingOffset) {
  UCHAR buffer[] = {0x40};
  FDK_BITSTREAM bitstream = MakeBitstream(buffer, 2);
  INT leftStart = 0;
  INT rightStart = 0;

  const UINT bit = HcrGetABitFromBitstream(&bitstream, 1, &leftStart,
                                           &rightStart, FROM_RIGHT_TO_LEFT);

  EXPECT_EQ(bit, 1U);
  EXPECT_EQ(leftStart, 0);
  EXPECT_EQ(rightStart, -1);
}
