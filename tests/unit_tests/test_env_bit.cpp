#include <gtest/gtest.h>

#include "cmondata.h"
#include "env_bit.h"

namespace {

struct SbrBitstreamHarness {
  COMMON_DATA common = {};
  FDK_CRCINFO crc = {};
  UCHAR sbrBuffer[32] = {};
  UCHAR writeBuffer[32] = {};

  SbrBitstreamHarness() {
    FDKinitBitStream(&common.sbrBitbuf, sbrBuffer, sizeof(sbrBuffer), 0,
                     BS_WRITER);
  }

  INT Init(UINT flags) {
    return FDKsbrEnc_InitSbrBitstream(&common, writeBuffer, sizeof(writeBuffer),
                                      &crc, flags);
  }

  UINT ReadTmpWriteBits(UINT nBits) {
    UINT validBits = FDKgetValidBits(&common.tmpWriteBitbuf);
    FDK_BITSTREAM reader = {};
    FDKinitBitStream(&reader, writeBuffer, sizeof(writeBuffer), validBits,
                     BS_READER);
    return FDKreadBits(&reader, nBits);
  }
};

}  // namespace

TEST(FDKsbrEncInitSbrBitstreamTest, InitializesWithoutCrcBits) {
  SbrBitstreamHarness harness;

  INT crcRegion = harness.Init(0);

  EXPECT_EQ(crcRegion, 0);
  EXPECT_EQ(FDKgetValidBits(&harness.common.sbrBitbuf), 0U);
  EXPECT_EQ(FDKgetValidBits(&harness.common.tmpWriteBitbuf), 0U);
}

TEST(FDKsbrEncInitSbrBitstreamTest, WritesClassicCrcPlaceholder) {
  SbrBitstreamHarness harness;

  INT crcRegion = harness.Init(SBR_SYNTAX_CRC);

  EXPECT_EQ(crcRegion, 0);
  EXPECT_EQ(FDKgetValidBits(&harness.common.sbrBitbuf),
            (UINT)SI_SBR_CRC_BITS);
}

TEST(FDKsbrEncInitSbrBitstreamTest, StartsDrmCrcRegion) {
  SbrBitstreamHarness harness;

  INT crcRegion = harness.Init(SBR_SYNTAX_CRC | SBR_SYNTAX_DRM_CRC);

  EXPECT_EQ(crcRegion, 0);
  EXPECT_EQ(FDKgetValidBits(&harness.common.sbrBitbuf),
            (UINT)SI_SBR_DRM_CRC_BITS);
}

TEST(FDKsbrEncAssembleSbrBitstreamTest, AcceptsNullCommonData) {
  EXPECT_NO_FATAL_FAILURE(FDKsbrEnc_AssembleSbrBitstream(nullptr, nullptr, 0, 0));
}

TEST(FDKsbrEncAssembleSbrBitstreamTest, AddsFillBitsForNonLowDelayPayload) {
  SbrBitstreamHarness harness;
  harness.Init(0);
  FDKwriteBits(&harness.common.sbrBitbuf, 0xAB, 8);
  harness.common.sbrHdrBits = 2;
  harness.common.sbrDataBits = 6;

  FDKsbrEnc_AssembleSbrBitstream(&harness.common, &harness.crc, 0, 0);

  EXPECT_EQ(harness.common.sbrFillBits, 4);
  EXPECT_EQ(FDKgetValidBits(&harness.common.sbrBitbuf), 12U);
}

TEST(FDKsbrEncAssembleSbrBitstreamTest, SkipsFillBitsForLowDelayPayload) {
  SbrBitstreamHarness harness;
  harness.Init(0);
  FDKwriteBits(&harness.common.sbrBitbuf, 0xAB, 8);
  harness.common.sbrHdrBits = 2;
  harness.common.sbrDataBits = 6;

  FDKsbrEnc_AssembleSbrBitstream(&harness.common, &harness.crc, 0,
                                 SBR_SYNTAX_LOW_DELAY);

  EXPECT_EQ(harness.common.sbrFillBits, 0);
  EXPECT_EQ(FDKgetValidBits(&harness.common.sbrBitbuf), 8U);
}

TEST(FDKsbrEncAssembleSbrBitstreamTest, WritesClassicCrcBits) {
  SbrBitstreamHarness harness;
  harness.Init(SBR_SYNTAX_CRC);
  FDKwriteBits(&harness.common.sbrBitbuf, 0x2A, 6);
  harness.common.sbrHdrBits = 2;
  harness.common.sbrDataBits = 4;

  FDKsbrEnc_AssembleSbrBitstream(&harness.common, &harness.crc, 0,
                                 SBR_SYNTAX_CRC);

  EXPECT_EQ(harness.common.sbrFillBits, 4);
  EXPECT_EQ(FDKgetValidBits(&harness.common.tmpWriteBitbuf),
            (UINT)SI_SBR_CRC_BITS);
}

TEST(FDKsbrEncAssembleSbrBitstreamTest, WritesClassicCrcForFlushedPayload) {
  SbrBitstreamHarness harness;
  harness.Init(0);
  FDKwriteBits(&harness.common.sbrBitbuf, 0xFFFFFFFFU, 32);
  harness.common.sbrHdrBits = 0;
  harness.common.sbrDataBits = 32;

  FDKsbrEnc_AssembleSbrBitstream(&harness.common, &harness.crc, 0,
                                 SBR_SYNTAX_CRC);

  EXPECT_EQ(harness.ReadTmpWriteBits(SI_SBR_CRC_BITS), 0x158U);
}

TEST(FDKsbrEncAssembleSbrBitstreamTest, WritesDrmCrcBits) {
  SbrBitstreamHarness harness;
  INT crcRegion = harness.Init(SBR_SYNTAX_CRC | SBR_SYNTAX_DRM_CRC);
  FDKwriteBits(&harness.common.sbrBitbuf, 0x55, 8);

  FDKsbrEnc_AssembleSbrBitstream(&harness.common, &harness.crc, crcRegion,
                                 SBR_SYNTAX_DRM_CRC);

  EXPECT_EQ(FDKgetValidBits(&harness.common.tmpWriteBitbuf),
            (UINT)SI_SBR_DRM_CRC_BITS);
}
