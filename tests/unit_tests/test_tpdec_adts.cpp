#include <array>
#include <initializer_list>

#include <gtest/gtest.h>

#define STRUCT_ADTS TPENC_STRUCT_ADTS
#define HANDLE_ADTS HANDLE_TPENC_ADTS
#define adtsWrite_Init adtsWrite_Init_for_test
#define adtsWrite_GetHeaderBits adtsWrite_GetHeaderBits_for_test
#define adtsWrite_EncodeHeader adtsWrite_EncodeHeader_for_test
#define adtsWrite_EndRawDataBlock adtsWrite_EndRawDataBlock_for_test
#define adtsWrite_CrcStartReg adtsWrite_CrcStartReg_for_test
#define adtsWrite_CrcEndReg adtsWrite_CrcEndReg_for_test
#include "../../libMpegTPEnc/src/tpenc_adts.cpp"
#undef adtsWrite_CrcEndReg
#undef adtsWrite_CrcStartReg
#undef adtsWrite_EndRawDataBlock
#undef adtsWrite_EncodeHeader
#undef adtsWrite_GetHeaderBits
#undef adtsWrite_Init
#undef HANDLE_ADTS
#undef STRUCT_ADTS

#include "tpdec_adts.h"

namespace {

struct EncodedFrame {
  std::array<UCHAR, 256> buffer = {};
  UINT validBits = 0;
};

struct BitField {
  UINT value;
  UINT bits;
};

struct ManualAdtsHeader {
  UINT mpegId = 1;
  UINT layer = 0;
  UINT protectionAbsent = 1;
  UINT profile = 1;
  UINT sampleRateIndex = 4;
  UINT privateBit = 0;
  UINT channelConfig = 2;
  UINT original = 0;
  UINT home = 0;
  UINT copyrightId = 0;
  UINT copyrightStart = 0;
  UINT frameLengthBytes = 8;
  UINT bufferFullness = 0x7FF;
  UINT rawBlocks = 0;
};

CODER_CONFIG MakeConfig(UINT flags = 0, int nSubFrames = 1) {
  CODER_CONFIG config = {};
  config.aot = AOT_AAC_LC;
  config.channelMode = MODE_2;
  config.samplingRate = 44100;
  config.nSubFrames = nSubFrames;
  config.flags = flags;
  return config;
}

FDK_BITSTREAM MakeWriter(std::array<UCHAR, 256>* buffer) {
  FDK_BITSTREAM bitstream;
  FDKinitBitStream(&bitstream, buffer->data(), buffer->size(), 0, BS_WRITER);
  return bitstream;
}

FDK_BITSTREAM MakeReader(std::array<UCHAR, 256>* buffer, UINT validBits) {
  FDK_BITSTREAM bitstream;
  FDKinitBitStream(&bitstream, buffer->data(), buffer->size(), validBits,
                   BS_READER);
  return bitstream;
}

void PadBits(FDK_BITSTREAM* writer, UINT totalBits) {
  while (FDKgetValidBits(writer) < totalBits) {
    const UINT remaining = totalBits - FDKgetValidBits(writer);
    const UINT width = remaining > 24 ? 24 : remaining;
    FDKwriteBits(writer, 0, width);
  }
}

EncodedFrame BuildEncodedFrame(UINT flags, int nSubFrames,
                               std::initializer_list<UCHAR> payloadBytes,
                               UINT bufferFullness = 0x7FF) {
  EncodedFrame frame;
  TPENC_STRUCT_ADTS adts = {};
  CODER_CONFIG config = MakeConfig(flags, nSubFrames);
  FDK_BITSTREAM writer = MakeWriter(&frame.buffer);

  if (adtsWrite_Init_for_test(&adts, &config) != 0) {
    return frame;
  }

  for (UCHAR payload : payloadBytes) {
    if (adtsWrite_EncodeHeader_for_test(&adts, &writer, bufferFullness, 8) !=
        0) {
      frame.validBits = 0;
      return frame;
    }

    const int crcRegion = adtsWrite_CrcStartReg_for_test(&adts, &writer, 0);
    FDKwriteBits(&writer, payload, 8);
    adtsWrite_CrcEndReg_for_test(&adts, &writer, crcRegion);

    int bits = static_cast<int>(FDKgetValidBits(&writer));
    adtsWrite_EndRawDataBlock_for_test(&adts, &writer, &bits);
  }

  frame.validBits = FDKgetValidBits(&writer);
  return frame;
}

EncodedFrame BuildManualFrame(const ManualAdtsHeader& header,
                              std::initializer_list<BitField> tail = {},
                              UINT totalBits = 0) {
  EncodedFrame frame;
  FDK_BITSTREAM writer = MakeWriter(&frame.buffer);

  FDKwriteBits(&writer, ADTS_SYNCWORD, 12);
  FDKwriteBits(&writer, header.mpegId, 1);
  FDKwriteBits(&writer, header.layer, 2);
  FDKwriteBits(&writer, header.protectionAbsent, 1);
  FDKwriteBits(&writer, header.profile, 2);
  FDKwriteBits(&writer, header.sampleRateIndex, 4);
  FDKwriteBits(&writer, header.privateBit, 1);
  FDKwriteBits(&writer, header.channelConfig, 3);
  FDKwriteBits(&writer, header.original, 1);
  FDKwriteBits(&writer, header.home, 1);
  FDKwriteBits(&writer, header.copyrightId, 1);
  FDKwriteBits(&writer, header.copyrightStart, 1);
  FDKwriteBits(&writer, header.frameLengthBytes, 13);
  FDKwriteBits(&writer, header.bufferFullness, 11);
  FDKwriteBits(&writer, header.rawBlocks, 2);

  for (const BitField& field : tail) {
    FDKwriteBits(&writer, field.value, field.bits);
  }

  PadBits(&writer, totalBits == 0 ? header.frameLengthBytes * 8 : totalBits);
  frame.validBits = FDKgetValidBits(&writer);
  return frame;
}

HANDLE_FDK_BITSTREAM PrepareReaderAfterSync(FDK_BITSTREAM* reader) {
  EXPECT_EQ(FDKreadBits(reader, ADTS_SYNCLENGTH), ADTS_SYNCWORD);
  return reader;
}

void FlipBit(std::array<UCHAR, 256>* buffer, UINT bitIndex) {
  const UINT byteIndex = bitIndex / 8;
  const UINT bitInByte = 7 - (bitIndex % 8);
  (*buffer)[byteIndex] ^= static_cast<UCHAR>(1U << bitInByte);
}

void PatchProtectedHeaderCrc(EncodedFrame* frame, UINT rawBlocks) {
  FDK_CRCINFO crcInfo;
  FDKcrcInit(&crcInfo, 0x8005, 0xFFFF, 16);
  FDKcrcReset(&crcInfo);

  FDK_BITSTREAM writer = MakeWriter(&frame->buffer);
  const int crcRegion = FDKcrcStartReg(&crcInfo, &writer, 0);
  FDKpushFor(&writer, 56 - 28 + 2);
  FDKwriteBits(&writer, frame->validBits >> 3, 13);
  FDKpushFor(&writer, 11 + 2 + rawBlocks * 16);
  FDKcrcEndReg(&crcInfo, &writer, crcRegion);
  FDKwriteBits(&writer, FDKcrcGetCRC(&crcInfo), 16);
  FDKsyncCache(&writer);
}

EncodedFrame BuildProtectedMultiblockFrame() {
  ManualAdtsHeader header;
  header.protectionAbsent = 0;
  header.frameLengthBytes = 22;
  header.bufferFullness = 0x123;
  header.rawBlocks = 2;

  EncodedFrame frame =
      BuildManualFrame(header,
                       {{3, 16}, {6, 16}, {0, 16}, {0xA5, 8}, {0, 16},
                        {0x5A, 8}, {0, 16}, {0x3C, 8}, {0, 16}},
                       176);
  PatchProtectedHeaderCrc(&frame, header.rawBlocks);
  return frame;
}

}  // namespace

TEST(AdtsReadCrcTest, IgnoresCrcRegionsWhenProtectionIsAbsent) {
  STRUCT_ADTS adts = {};
  adts.bs.protection_absent = 1;
  adtsRead_CrcInit(&adts);

  std::array<UCHAR, 256> buffer = {};
  FDK_BITSTREAM reader = MakeReader(&buffer, 0);

  EXPECT_EQ(adtsRead_CrcStartReg(&adts, &reader, 0), 0);
  adtsRead_CrcEndReg(&adts, &reader, 7);
  EXPECT_EQ(adtsRead_CrcCheck(&adts), TRANSPORTDEC_OK);
}

TEST(AdtsReadCrcTest, ReportsMismatchedChecksumWhenProtectionIsPresent) {
  STRUCT_ADTS adts = {};
  adts.bs.protection_absent = 0;
  adtsRead_CrcInit(&adts);

  std::array<UCHAR, 256> buffer = {};
  FDK_BITSTREAM writer = MakeWriter(&buffer);
  ASSERT_EQ(FDKwriteBits(&writer, 0xA5, 8), 8U);

  FDK_BITSTREAM reader = MakeReader(&buffer, FDKgetValidBits(&writer));
  const int region = adtsRead_CrcStartReg(&adts, &reader, 0);
  ASSERT_GE(region, 0);
  EXPECT_EQ(FDKreadBits(&reader, 8), 0xA5U);
  adtsRead_CrcEndReg(&adts, &reader, region);

  adts.crcReadValue = FDKcrcGetCRC(&adts.crcInfo);
  EXPECT_EQ(adtsRead_CrcCheck(&adts), TRANSPORTDEC_OK);

  adts.crcReadValue ^= 0xFFFFU;
  EXPECT_EQ(adtsRead_CrcCheck(&adts), TRANSPORTDEC_CRC_ERROR);
}

TEST(AdtsReadDecodeHeaderTest, RejectsIncompleteHeader) {
  std::array<UCHAR, 256> buffer = {};
  FDK_BITSTREAM writer = MakeWriter(&buffer);
  FDKwriteBits(&writer, ADTS_SYNCWORD, ADTS_SYNCLENGTH);
  FDKwriteBits(&writer, 0, 20);

  FDK_BITSTREAM reader = MakeReader(&buffer, FDKgetValidBits(&writer));
  PrepareReaderAfterSync(&reader);

  STRUCT_ADTS adts = {};
  CSAudioSpecificConfig asc = {};
  EXPECT_EQ(adtsRead_DecodeHeader(&adts, &asc, &reader, 1),
            TRANSPORTDEC_NOT_ENOUGH_BITS);
}

TEST(AdtsReadDecodeHeaderTest, RejectsFramesThatClaimMoreBitsThanAvailable) {
  ManualAdtsHeader header;
  header.frameLengthBytes = 9;
  const EncodedFrame frame = BuildManualFrame(header, {}, 64);
  FDK_BITSTREAM reader = MakeReader(&const_cast<EncodedFrame&>(frame).buffer,
                                    frame.validBits);
  PrepareReaderAfterSync(&reader);

  STRUCT_ADTS adts = {};
  CSAudioSpecificConfig asc = {};
  EXPECT_EQ(adtsRead_DecodeHeader(&adts, &asc, &reader, 1),
            TRANSPORTDEC_NOT_ENOUGH_BITS);
}

TEST(AdtsReadDecodeHeaderTest, RejectsUnsupportedLayerAndSamplingRateIndex) {
  ManualAdtsHeader invalidLayerHeader;
  invalidLayerHeader.layer = 1;
  invalidLayerHeader.frameLengthBytes = 8;
  EncodedFrame invalidLayer = BuildManualFrame(invalidLayerHeader);
  FDK_BITSTREAM layerReader = MakeReader(&invalidLayer.buffer, invalidLayer.validBits);
  PrepareReaderAfterSync(&layerReader);

  STRUCT_ADTS adts = {};
  CSAudioSpecificConfig asc = {};
  EXPECT_EQ(adtsRead_DecodeHeader(&adts, &asc, &layerReader, 1),
            TRANSPORTDEC_UNSUPPORTED_FORMAT);

  ManualAdtsHeader invalidRateHeader;
  invalidRateHeader.sampleRateIndex = 13;
  invalidRateHeader.frameLengthBytes = 8;
  EncodedFrame invalidRate = BuildManualFrame(invalidRateHeader);
  FDK_BITSTREAM rateReader = MakeReader(&invalidRate.buffer, invalidRate.validBits);
  PrepareReaderAfterSync(&rateReader);

  EXPECT_EQ(adtsRead_DecodeHeader(&adts, &asc, &rateReader, 1),
            TRANSPORTDEC_UNSUPPORTED_FORMAT);
}

TEST(AdtsReadDecodeHeaderTest, RejectsMpeg4HeadersWhenDecoderCannotHandleThem) {
  ManualAdtsHeader header;
  header.mpegId = 0;
  header.frameLengthBytes = 8;
  const EncodedFrame frame = BuildManualFrame(header);
  FDK_BITSTREAM reader = MakeReader(&const_cast<EncodedFrame&>(frame).buffer,
                                    frame.validBits);
  PrepareReaderAfterSync(&reader);

  STRUCT_ADTS adts = {};
  adts.decoderCanDoMpeg4 = 0;
  CSAudioSpecificConfig asc = {};
  EXPECT_EQ(adtsRead_DecodeHeader(&adts, &asc, &reader, 1),
            TRANSPORTDEC_UNSUPPORTED_FORMAT);
}

TEST(AdtsReadDecodeHeaderTest, ReturnsNotEnoughBitsWhenBufferFullnessIsNotMet) {
  ManualAdtsHeader header;
  header.bufferFullness = 1;
  header.frameLengthBytes = 8;
  const EncodedFrame frame = BuildManualFrame(header, {}, 64);
  FDK_BITSTREAM reader = MakeReader(&const_cast<EncodedFrame&>(frame).buffer,
                                    frame.validBits);
  PrepareReaderAfterSync(&reader);

  STRUCT_ADTS adts = {};
  adts.BufferFullnesStartFlag = 1;
  CSAudioSpecificConfig asc = {};
  EXPECT_EQ(adtsRead_DecodeHeader(&adts, &asc, &reader, 0),
            TRANSPORTDEC_NOT_ENOUGH_BITS);
  EXPECT_EQ(adts.BufferFullnesStartFlag, 1);
}

TEST(AdtsReadDecodeHeaderTest,
     ReturnsSyncErrorWhenBufferFullnessExceedsTransportCapacity) {
  const EncodedFrame frame = BuildManualFrame(
      [] {
        ManualAdtsHeader header;
        header.channelConfig = 13;
        header.bufferFullness = 0x7FE;
        header.frameLengthBytes = 8;
        return header;
      }(),
      {}, 64);
  FDK_BITSTREAM reader = MakeReader(&const_cast<EncodedFrame&>(frame).buffer,
                                    frame.validBits);
  PrepareReaderAfterSync(&reader);

  STRUCT_ADTS adts = {};
  adts.BufferFullnesStartFlag = 1;
  CSAudioSpecificConfig asc = {};
  EXPECT_EQ(adtsRead_DecodeHeader(&adts, &asc, &reader, 0),
            TRANSPORTDEC_SYNC_ERROR);
}

TEST(AdtsReadDecodeHeaderTest, ClearsBufferFullnessStartFlagAfterFirstFullFrame) {
  ManualAdtsHeader header;
  header.bufferFullness = 0;
  header.frameLengthBytes = 8;
  const EncodedFrame frame = BuildManualFrame(header, {}, 64);
  FDK_BITSTREAM reader = MakeReader(&const_cast<EncodedFrame&>(frame).buffer,
                                    frame.validBits);
  PrepareReaderAfterSync(&reader);

  STRUCT_ADTS adts = {};
  adts.BufferFullnesStartFlag = 1;
  CSAudioSpecificConfig asc = {};
  ASSERT_EQ(adtsRead_DecodeHeader(&adts, &asc, &reader, 0), TRANSPORTDEC_OK);
  EXPECT_EQ(adts.BufferFullnesStartFlag, 0);
  EXPECT_EQ(adts.bs.frame_length, 8);
  EXPECT_EQ(asc.m_channelConfiguration, 2);
  EXPECT_EQ(asc.m_samplingFrequency, 44100U);
}

TEST(AdtsReadDecodeHeaderTest, ParsesProtectedSingleBlockHeaders) {
  ManualAdtsHeader header;
  header.protectionAbsent = 0;
  header.frameLengthBytes = 10;
  const EncodedFrame frame =
      BuildManualFrame(header, {{0, 16}, {0xA5, 8}}, 80);

  FDK_BITSTREAM reader = MakeReader(
      &const_cast<EncodedFrame&>(frame).buffer, frame.validBits);
  PrepareReaderAfterSync(&reader);

  STRUCT_ADTS adts = {};
  CSAudioSpecificConfig asc = {};
  ASSERT_EQ(adtsRead_DecodeHeader(&adts, &asc, &reader, 1), TRANSPORTDEC_OK);

  EXPECT_EQ(adts.bs.protection_absent, 0);
  EXPECT_EQ(adts.bs.num_raw_blocks, 0);
  EXPECT_EQ(adts.bs.frame_length, 10);
  EXPECT_EQ(adts.crcReadValue, 0);
  EXPECT_EQ(asc.m_channelConfiguration, 2);
  EXPECT_EQ(asc.m_samplesPerFrame, 1024U);
}

TEST(AdtsReadDecodeHeaderTest, RejectsProtectedMultiblockHeaderWhenCrcMismatches) {
  EncodedFrame frame = BuildProtectedMultiblockFrame();
  ASSERT_GT(frame.validBits, 0U);
  FlipBit(&frame.buffer, 88);

  FDK_BITSTREAM reader = MakeReader(&frame.buffer, frame.validBits);
  PrepareReaderAfterSync(&reader);

  STRUCT_ADTS adts = {};
  CSAudioSpecificConfig asc = {};
  EXPECT_EQ(adtsRead_DecodeHeader(&adts, &asc, &reader, 1),
            TRANSPORTDEC_CRC_ERROR);
}

TEST(AdtsReadDecodeHeaderTest, RestoresPreviousPceWhenImplicitConfigOmitsNewPce) {
  const EncodedFrame frame = BuildManualFrame(
      [] {
        ManualAdtsHeader header;
        header.mpegId = 1;
        header.channelConfig = 0;
        header.frameLengthBytes = 8;
        return header;
      }(),
      {{0, 3}}, 64);
  FDK_BITSTREAM reader = MakeReader(&const_cast<EncodedFrame&>(frame).buffer,
                                    frame.validBits);
  PrepareReaderAfterSync(&reader);

  STRUCT_ADTS adts = {};
  adts.bs.mpeg_id = 1;
  adts.bs.sample_freq_index = 4;
  adts.bs.channel_config = 0;

  CSAudioSpecificConfig asc = {};
  CProgramConfig_Init(&asc.m_progrConfigElement);
  asc.m_progrConfigElement.isValid = 1;
  asc.m_progrConfigElement.Profile = 2;
  asc.m_progrConfigElement.NumChannels = 4;
  asc.m_progrConfigElement.SamplingFrequencyIndex = 4;

  ASSERT_EQ(adtsRead_DecodeHeader(&adts, &asc, &reader, 1), TRANSPORTDEC_OK);
  EXPECT_EQ(asc.m_progrConfigElement.isValid, 1);
  EXPECT_EQ(asc.m_progrConfigElement.Profile, 2);
  EXPECT_EQ(asc.m_progrConfigElement.NumChannels, 4);
}

TEST(AdtsReadDecodeHeaderTest,
     RejectsImplicitMpeg4ConfigWhenNoCurrentOrPreviousPceExists) {
  const EncodedFrame frame = BuildManualFrame(
      [] {
        ManualAdtsHeader header;
        header.mpegId = 0;
        header.channelConfig = 0;
        header.frameLengthBytes = 8;
        return header;
      }(),
      {{0, 3}}, 64);
  FDK_BITSTREAM reader = MakeReader(&const_cast<EncodedFrame&>(frame).buffer,
                                    frame.validBits);
  PrepareReaderAfterSync(&reader);

  STRUCT_ADTS adts = {};
  adts.decoderCanDoMpeg4 = 1;
  CSAudioSpecificConfig asc = {};
  EXPECT_EQ(adtsRead_DecodeHeader(&adts, &asc, &reader, 1),
            TRANSPORTDEC_UNSUPPORTED_FORMAT);
}

TEST(AdtsReadGetRawDataBlockLengthTest, HandlesSingleBlockFrames) {
  STRUCT_ADTS adts = {};
  adts.bs.num_raw_blocks = 0;
  adts.bs.frame_length = 12;
  adts.bs.protection_absent = 1;
  EXPECT_EQ(adtsRead_GetRawDataBlockLength(&adts, 0), (12 - 7) << 3);

  adts.bs.protection_absent = 0;
  EXPECT_EQ(adtsRead_GetRawDataBlockLength(&adts, 0), ((12 - 7) << 3) - 16);
}

TEST(AdtsReadGetRawDataBlockLengthTest, HandlesProtectedMultiblockAndPceOffsets) {
  STRUCT_ADTS adts = {};
  adts.bs.num_raw_blocks = 2;
  adts.bs.protection_absent = 1;
  EXPECT_EQ(adtsRead_GetRawDataBlockLength(&adts, 1), -1);

  adts.bs.protection_absent = 0;
  adts.rawDataBlockDist[0] = 3;
  adts.rawDataBlockDist[1] = 4;
  adts.bs.num_pce_bits = 8;
  EXPECT_EQ(adtsRead_GetRawDataBlockLength(&adts, -1), -1);
  EXPECT_EQ(adtsRead_GetRawDataBlockLength(&adts, 4), -1);
  EXPECT_EQ(adtsRead_GetRawDataBlockLength(&adts, 0), (3 << 3) - 16 - 8);
  EXPECT_EQ(adtsRead_GetRawDataBlockLength(&adts, 1), (4 << 3) - 16);
}
