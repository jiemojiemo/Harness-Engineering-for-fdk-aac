#include <gtest/gtest.h>

#include "rvlcbit.h"

namespace {

FDK_BITSTREAM MakeBitstream(UCHAR *buffer, UINT validBits) {
  FDK_BITSTREAM bitstream;
  FDKinitBitStream(&bitstream, buffer, 1, validBits);
  return bitstream;
}

}  // namespace

TEST(RvlcReadBitFromBitstreamTest, ReadsForwardFromCurrentAnchor) {
  UCHAR buffer[] = {0x80};
  FDK_BITSTREAM bitstream = MakeBitstream(buffer, 1);
  INT position = 0;

  const UCHAR bit = rvlcReadBitFromBitstream(&bitstream, 1, &position, FWD);

  EXPECT_EQ(bit, 1);
  EXPECT_EQ(position, 1);
}

TEST(RvlcReadBitFromBitstreamTest, ReadsForwardAfterApplyingPositionOffset) {
  UCHAR buffer[] = {0x40};
  FDK_BITSTREAM bitstream = MakeBitstream(buffer, 2);
  INT position = 0;

  const UCHAR bit = rvlcReadBitFromBitstream(&bitstream, 1, &position, FWD);

  EXPECT_EQ(bit, 1);
  EXPECT_EQ(position, 1);
}

TEST(RvlcReadBitFromBitstreamTest, ReadsBackwardFromCurrentAnchor) {
  UCHAR buffer[] = {0x00};
  FDK_BITSTREAM bitstream = MakeBitstream(buffer, 1);
  INT position = 0;

  const UCHAR bit = rvlcReadBitFromBitstream(&bitstream, 1, &position, BWD);

  EXPECT_EQ(bit, 0);
  EXPECT_EQ(position, -1);
}

TEST(RvlcReadBitFromBitstreamTest, ReadsBackwardAfterApplyingPositionOffset) {
  UCHAR buffer[] = {0x40};
  FDK_BITSTREAM bitstream = MakeBitstream(buffer, 2);
  INT position = 0;

  const UCHAR bit = rvlcReadBitFromBitstream(&bitstream, 1, &position, BWD);

  EXPECT_EQ(bit, 1);
  EXPECT_EQ(position, -1);
}
