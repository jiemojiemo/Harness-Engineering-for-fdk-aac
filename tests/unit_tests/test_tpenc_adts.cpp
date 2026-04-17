#include <array>

#include <gtest/gtest.h>

#include "tpenc_adts.h"

namespace {

CODER_CONFIG MakeConfig(UINT flags = 0, int nSubFrames = 1,
                        AUDIO_OBJECT_TYPE aot = AOT_AAC_LC) {
  CODER_CONFIG config = {};
  config.aot = aot;
  config.channelMode = MODE_2;
  config.samplingRate = 44100;
  config.nSubFrames = nSubFrames;
  config.flags = flags;
  return config;
}

FDK_BITSTREAM MakeWriter(std::array<UCHAR, 128> *buffer) {
  FDK_BITSTREAM bitstream;
  FDKinitBitStream(&bitstream, buffer->data(), buffer->size(), 0, BS_WRITER);
  return bitstream;
}

struct AdtsHeaderFields {
  UINT syncword;
  UINT mpegId;
  UINT layer;
  UINT protectionAbsent;
  UINT profile;
  UINT sampleRateIndex;
  UINT privateBit;
  UINT channelConfig;
  UINT original;
  UINT home;
  UINT copyrightId;
  UINT copyrightStart;
  UINT frameLengthBytes;
  UINT bufferFullness;
  UINT rawBlocks;
};

AdtsHeaderFields ReadHeader(std::array<UCHAR, 128> *buffer, UINT validBits) {
  FDK_BITSTREAM reader;
  FDKinitBitStream(&reader, buffer->data(), buffer->size(), validBits,
                   BS_READER);

  AdtsHeaderFields fields = {};
  fields.syncword = FDKreadBits(&reader, 12);
  fields.mpegId = FDKreadBits(&reader, 1);
  fields.layer = FDKreadBits(&reader, 2);
  fields.protectionAbsent = FDKreadBits(&reader, 1);
  fields.profile = FDKreadBits(&reader, 2);
  fields.sampleRateIndex = FDKreadBits(&reader, 4);
  fields.privateBit = FDKreadBits(&reader, 1);
  fields.channelConfig = FDKreadBits(&reader, 3);
  fields.original = FDKreadBits(&reader, 1);
  fields.home = FDKreadBits(&reader, 1);
  fields.copyrightId = FDKreadBits(&reader, 1);
  fields.copyrightStart = FDKreadBits(&reader, 1);
  fields.frameLengthBytes = FDKreadBits(&reader, 13);
  fields.bufferFullness = FDKreadBits(&reader, 11);
  fields.rawBlocks = FDKreadBits(&reader, 2);
  return fields;
}

}  // namespace

TEST(AdtsWriteInitTest, RejectsOutOfRangeSubframeCountsAndAots) {
  STRUCT_ADTS adts = {};

  CODER_CONFIG noSubframes = MakeConfig(0, 0);
  CODER_CONFIG tooManySubframes = MakeConfig(0, 5);
  CODER_CONFIG zeroAot = MakeConfig(0, 1, AOT_NULL_OBJECT);
  CODER_CONFIG unsupportedAot = MakeConfig(0, 1, AOT_SBR);

  EXPECT_EQ(adtsWrite_Init(&adts, &noSubframes), -1);
  EXPECT_EQ(adtsWrite_Init(&adts, &tooManySubframes), -1);
  EXPECT_EQ(adtsWrite_Init(&adts, &zeroAot), -1);
  EXPECT_EQ(adtsWrite_Init(&adts, &unsupportedAot), -1);
}

TEST(AdtsWriteInitTest, CopiesProtectedMpeg4ConfigIntoHeaderState) {
  STRUCT_ADTS adts = {};
  CODER_CONFIG config = MakeConfig(CC_MPEG_ID | CC_PROTECTION, 3);
  config.channelConfigZero = 1;
  config.samplingRate = 48000;

  const INT result = adtsWrite_Init(&adts, &config);

  ASSERT_EQ(result, 0);
  EXPECT_EQ(adts.mpeg_id, 0);
  EXPECT_EQ(adts.protection_absent, 0);
  EXPECT_EQ(adts.profile, 1);
  EXPECT_EQ(adts.sample_freq_index, 3);
  EXPECT_EQ(adts.sample_freq, 48000);
  EXPECT_EQ(adts.channel_mode, MODE_2);
  EXPECT_EQ(adts.num_raw_blocks, 2);
  EXPECT_EQ(adts.channel_config_zero, 1);
  EXPECT_EQ(adts.currentBlock, 0);
}

TEST(AdtsWriteInitTest, DefaultsToUnprotectedMpeg2StateWithoutFlags) {
  STRUCT_ADTS adts = {};
  CODER_CONFIG config = MakeConfig();

  const INT result = adtsWrite_Init(&adts, &config);

  ASSERT_EQ(result, 0);
  EXPECT_EQ(adts.mpeg_id, 1);
  EXPECT_EQ(adts.protection_absent, 1);
  EXPECT_EQ(adts.num_raw_blocks, 0);
}

TEST(AdtsWriteGetHeaderBitsTest, ReturnsCurrentBlockHeaderOverhead) {
  STRUCT_ADTS adts = {};

  adts.currentBlock = 0;
  adts.protection_absent = 1;
  adts.num_raw_blocks = 0;
  EXPECT_EQ(adtsWrite_GetHeaderBits(&adts), 56);
  EXPECT_EQ(adts.headerBits, 56);

  adts.protection_absent = 0;
  EXPECT_EQ(adtsWrite_GetHeaderBits(&adts), 72);

  adts.num_raw_blocks = 2;
  EXPECT_EQ(adtsWrite_GetHeaderBits(&adts), 120);

  adts.currentBlock = 1;
  EXPECT_EQ(adtsWrite_GetHeaderBits(&adts), 16);

  adts.protection_absent = 1;
  EXPECT_EQ(adtsWrite_GetHeaderBits(&adts), 0);
}

TEST(AdtsWriteCrcRegTest, SkipsCrcRegionWhenProtectionIsAbsent) {
  std::array<UCHAR, 128> buffer = {};
  FDK_BITSTREAM bitstream = MakeWriter(&buffer);
  STRUCT_ADTS adts = {};
  adts.protection_absent = 1;

  const int region = adtsWrite_CrcStartReg(&adts, &bitstream, 0);
  adtsWrite_CrcEndReg(&adts, &bitstream, region);

  EXPECT_EQ(region, 0);
  EXPECT_EQ(FDKgetValidBits(&bitstream), 0U);
}

TEST(AdtsWriteCrcRegTest, StartsAndEndsCrcRegionWhenProtectionIsPresent) {
  std::array<UCHAR, 128> buffer = {};
  FDK_BITSTREAM bitstream = MakeWriter(&buffer);
  STRUCT_ADTS adts = {};
  CODER_CONFIG config = MakeConfig(CC_PROTECTION);
  ASSERT_EQ(adtsWrite_Init(&adts, &config), 0);

  const int region = adtsWrite_CrcStartReg(&adts, &bitstream, 0);
  FDKwriteBits(&bitstream, 0xA5, 8);
  adtsWrite_CrcEndReg(&adts, &bitstream, region);

  EXPECT_GE(region, 0);
  EXPECT_EQ(FDKgetValidBits(&bitstream), 8U);
}

TEST(AdtsWriteEncodeHeaderTest, WritesUnprotectedSingleBlockHeaderFields) {
  std::array<UCHAR, 128> buffer = {};
  FDK_BITSTREAM bitstream = MakeWriter(&buffer);
  STRUCT_ADTS adts = {};
  CODER_CONFIG config = MakeConfig();
  ASSERT_EQ(adtsWrite_Init(&adts, &config), 0);

  const int result = adtsWrite_EncodeHeader(&adts, &bitstream, 0x321, 1024);

  ASSERT_EQ(result, 0);
  ASSERT_EQ(FDKgetValidBits(&bitstream), 56U);
  const AdtsHeaderFields header =
      ReadHeader(&buffer, FDKgetValidBits(&bitstream));
  EXPECT_EQ(header.syncword, 0xFFFU);
  EXPECT_EQ(header.mpegId, 1U);
  EXPECT_EQ(header.layer, 0U);
  EXPECT_EQ(header.protectionAbsent, 1U);
  EXPECT_EQ(header.profile, 1U);
  EXPECT_EQ(header.sampleRateIndex, 4U);
  EXPECT_EQ(header.channelConfig, 2U);
  EXPECT_EQ(header.frameLengthBytes, (1024U + 56U) >> 3);
  EXPECT_EQ(header.bufferFullness, 0x321U);
  EXPECT_EQ(header.rawBlocks, 0U);
}

TEST(AdtsWriteEncodeHeaderTest, WritesProtectedSingleBlockHeaderAndCrc) {
  std::array<UCHAR, 128> buffer = {};
  FDK_BITSTREAM bitstream = MakeWriter(&buffer);
  STRUCT_ADTS adts = {};
  CODER_CONFIG config = MakeConfig(CC_PROTECTION);
  ASSERT_EQ(adtsWrite_Init(&adts, &config), 0);

  const int result = adtsWrite_EncodeHeader(&adts, &bitstream, 0x222, 512);

  ASSERT_EQ(result, 0);
  ASSERT_EQ(FDKgetValidBits(&bitstream), 72U);
  const AdtsHeaderFields header =
      ReadHeader(&buffer, FDKgetValidBits(&bitstream));
  EXPECT_EQ(header.protectionAbsent, 0U);
  EXPECT_EQ(header.frameLengthBytes, (512U + 72U) >> 3);
  EXPECT_EQ(header.rawBlocks, 0U);
}

TEST(AdtsWriteEncodeHeaderTest, WritesProtectedMultiBlockHeaderOverhead) {
  std::array<UCHAR, 128> buffer = {};
  FDK_BITSTREAM bitstream = MakeWriter(&buffer);
  STRUCT_ADTS adts = {};
  CODER_CONFIG config = MakeConfig(CC_PROTECTION, 3);
  ASSERT_EQ(adtsWrite_Init(&adts, &config), 0);

  const int result = adtsWrite_EncodeHeader(&adts, &bitstream, 0x456, 2048);

  ASSERT_EQ(result, 0);
  ASSERT_EQ(FDKgetValidBits(&bitstream), 104U);
  const AdtsHeaderFields header =
      ReadHeader(&buffer, FDKgetValidBits(&bitstream));
  EXPECT_EQ(header.protectionAbsent, 0U);
  EXPECT_EQ(header.frameLengthBytes, (2048U + 120U) >> 3);
  EXPECT_EQ(header.bufferFullness, 0x456U);
  EXPECT_EQ(header.rawBlocks, 2U);
}

TEST(AdtsWriteEncodeHeaderTest, SkipsHeaderForLaterRawDataBlocks) {
  std::array<UCHAR, 128> buffer = {};
  FDK_BITSTREAM bitstream = MakeWriter(&buffer);
  STRUCT_ADTS adts = {};
  adts.currentBlock = 1;
  adts.protection_absent = 1;
  FDKwriteBits(&bitstream, 0xAB, 8);

  const int result = adtsWrite_EncodeHeader(&adts, &bitstream, 0x111, 256);

  ASSERT_EQ(result, 0);
  EXPECT_EQ(FDKgetValidBits(&bitstream), 8U);
  EXPECT_EQ(adts.subFrameStartBit, 8);
}

TEST(AdtsWriteEndRawDataBlockTest, AdvancesUnprotectedSingleBlock) {
  std::array<UCHAR, 128> buffer = {};
  FDK_BITSTREAM bitstream = MakeWriter(&buffer);
  STRUCT_ADTS adts = {};
  adts.protection_absent = 1;
  adts.num_raw_blocks = 0;
  adts.subFrameStartBit = 16;
  int bits = 56;

  adtsWrite_EndRawDataBlock(&adts, &bitstream, &bits);

  EXPECT_EQ(bits, 40);
  EXPECT_EQ(adts.currentBlock, 1);
}

TEST(AdtsWriteEndRawDataBlockTest, WritesProtectedSingleBlockCrc) {
  std::array<UCHAR, 128> buffer = {};
  FDK_BITSTREAM bitstream = MakeWriter(&buffer);
  STRUCT_ADTS adts = {};
  CODER_CONFIG config = MakeConfig(CC_PROTECTION);
  ASSERT_EQ(adtsWrite_Init(&adts, &config), 0);
  ASSERT_EQ(adtsWrite_EncodeHeader(&adts, &bitstream, 0x123, 512), 0);
  FDKwriteBits(&bitstream, 0xAB, 8);
  int bits = static_cast<int>(FDKgetValidBits(&bitstream));

  adtsWrite_EndRawDataBlock(&adts, &bitstream, &bits);

  EXPECT_EQ(bits, 80);
  EXPECT_EQ(adts.currentBlock, 1);
  EXPECT_EQ(FDKgetValidBits(&bitstream), 80U);
}

TEST(AdtsWriteEndRawDataBlockTest, AddsProtectedMultiBlockCrcOverhead) {
  std::array<UCHAR, 128> buffer = {};
  FDK_BITSTREAM bitstream = MakeWriter(&buffer);
  STRUCT_ADTS adts = {};
  CODER_CONFIG config = MakeConfig(CC_PROTECTION, 3);
  ASSERT_EQ(adtsWrite_Init(&adts, &config), 0);
  ASSERT_EQ(adtsWrite_EncodeHeader(&adts, &bitstream, 0x123, 2048), 0);
  FDKwriteBits(&bitstream, 0xA5, 8);
  int bits = static_cast<int>(FDKgetValidBits(&bitstream));

  adtsWrite_EndRawDataBlock(&adts, &bitstream, &bits);

  EXPECT_EQ(bits, 128);
  EXPECT_EQ(adts.currentBlock, 1);
  EXPECT_EQ(FDKgetValidBits(&bitstream), 128U);
}

TEST(AdtsWriteEndRawDataBlockTest, FinalizesProtectedMultiBlockFrame) {
  std::array<UCHAR, 128> buffer = {};
  FDK_BITSTREAM bitstream = MakeWriter(&buffer);
  STRUCT_ADTS adts = {};
  CODER_CONFIG config = MakeConfig(CC_PROTECTION, 3);
  ASSERT_EQ(adtsWrite_Init(&adts, &config), 0);

  ASSERT_EQ(adtsWrite_EncodeHeader(&adts, &bitstream, 0x123, 2048), 0);
  FDKwriteBits(&bitstream, 0xA5, 8);
  int bits = static_cast<int>(FDKgetValidBits(&bitstream));
  adtsWrite_EndRawDataBlock(&adts, &bitstream, &bits);
  ASSERT_EQ(adts.currentBlock, 1);

  ASSERT_EQ(adtsWrite_EncodeHeader(&adts, &bitstream, 0x123, 2048), 0);
  FDKwriteBits(&bitstream, 0x5A, 8);
  bits = static_cast<int>(FDKgetValidBits(&bitstream));
  adtsWrite_EndRawDataBlock(&adts, &bitstream, &bits);
  ASSERT_EQ(adts.currentBlock, 2);

  ASSERT_EQ(adtsWrite_EncodeHeader(&adts, &bitstream, 0x123, 2048), 0);
  FDKwriteBits(&bitstream, 0x3C, 8);
  bits = static_cast<int>(FDKgetValidBits(&bitstream));
  adtsWrite_EndRawDataBlock(&adts, &bitstream, &bits);

  EXPECT_EQ(bits, 24);
  EXPECT_EQ(adts.currentBlock, 3);
  EXPECT_EQ(FDKgetValidBits(&bitstream), 176U);
  const AdtsHeaderFields header =
      ReadHeader(&buffer, FDKgetValidBits(&bitstream));
  EXPECT_EQ(header.frameLengthBytes, 22U);
}

TEST(AdtsWriteEndRawDataBlockTest, FinalizesUnprotectedMultiBlockFrame) {
  std::array<UCHAR, 128> buffer = {};
  FDK_BITSTREAM bitstream = MakeWriter(&buffer);
  STRUCT_ADTS adts = {};
  CODER_CONFIG config = MakeConfig(0, 2);
  ASSERT_EQ(adtsWrite_Init(&adts, &config), 0);

  ASSERT_EQ(adtsWrite_EncodeHeader(&adts, &bitstream, 0x123, 1024), 0);
  FDKwriteBits(&bitstream, 0xA5, 8);
  int bits = static_cast<int>(FDKgetValidBits(&bitstream));
  adtsWrite_EndRawDataBlock(&adts, &bitstream, &bits);
  ASSERT_EQ(adts.currentBlock, 1);

  ASSERT_EQ(adtsWrite_EncodeHeader(&adts, &bitstream, 0x123, 1024), 0);
  FDKwriteBits(&bitstream, 0x5A, 8);
  bits = static_cast<int>(FDKgetValidBits(&bitstream));
  adtsWrite_EndRawDataBlock(&adts, &bitstream, &bits);

  EXPECT_EQ(bits, 8);
  EXPECT_EQ(adts.currentBlock, 2);
  EXPECT_EQ(FDKgetValidBits(&bitstream), 72U);
  const AdtsHeaderFields header =
      ReadHeader(&buffer, FDKgetValidBits(&bitstream));
  EXPECT_EQ(header.frameLengthBytes, 9U);
}
