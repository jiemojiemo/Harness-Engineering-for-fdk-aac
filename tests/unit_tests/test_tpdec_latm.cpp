#include <array>
#include <initializer_list>

#include <gtest/gtest.h>

#define CLatmDemux_GetValue CLatmDemux_GetValue_for_test
#define CLatmDemux_ReadAuChunkLengthInfo CLatmDemux_ReadAuChunkLengthInfo_for_test
#include "../../libMpegTPDec/src/tpdec_latm.cpp"
#undef CLatmDemux_GetValue
#undef CLatmDemux_ReadAuChunkLengthInfo

namespace {

struct BitWriter {
  std::array<UCHAR, 64> buffer = {};
  UINT validBits = 0;

  void Write(UINT value, UINT numberOfBits) {
    for (int bit = static_cast<int>(numberOfBits) - 1; bit >= 0; --bit) {
      if ((value & (1U << bit)) != 0) {
        buffer[validBits / 8] |= 1U << (7 - (validBits % 8));
      }
      ++validBits;
    }
  }

  FDK_BITSTREAM MakeBitstream() {
    FDK_BITSTREAM bitstream = {};
    FDKinitBitStream(&bitstream, buffer.data(), buffer.size(), validBits, BS_READER);
    return bitstream;
  }
};

BitWriter MakeValueStream(int prefix, std::initializer_list<UINT> bytes) {
  BitWriter writer;
  writer.Write(static_cast<UINT>(prefix), 2);
  for (UINT value : bytes) {
    writer.Write(value, 8);
  }
  return writer;
}

BitWriter MakeByteStream(std::initializer_list<UINT> bytes) {
  BitWriter writer;
  for (UINT value : bytes) {
    writer.Write(value, 8);
  }
  return writer;
}

}  // namespace

TEST(TpdecLatmHelpersTest, CLatmDemuxGetValueReadsSingleAndMultiByteValues) {
  {
    BitWriter writer = MakeValueStream(0, {0xAB});
    FDK_BITSTREAM bs = writer.MakeBitstream();

    EXPECT_EQ(CLatmDemux_GetValue_for_test(&bs), 0xABU);
  }

  {
    BitWriter writer = MakeValueStream(1, {0x01, 0x02});
    FDK_BITSTREAM bs = writer.MakeBitstream();

    EXPECT_EQ(CLatmDemux_GetValue_for_test(&bs), 0x0102U);
  }
}

TEST(TpdecLatmHelpersTest, CLatmDemuxReadAuChunkLengthInfoReturnsBitLengthOrError) {
  {
    BitWriter writer = MakeByteStream({0x02});
    FDK_BITSTREAM bs = writer.MakeBitstream();

    EXPECT_EQ(CLatmDemux_ReadAuChunkLengthInfo_for_test(&bs), 16);
  }

  {
    BitWriter writer = MakeByteStream({0xFF});
    FDK_BITSTREAM bs = writer.MakeBitstream();

    EXPECT_EQ(CLatmDemux_ReadAuChunkLengthInfo_for_test(&bs), -1);
  }
}

TEST(TpdecLatmHelpersTest, CLatmDemuxReadPayloadLengthInfoHandlesFramingAndOverflow) {
  CLatmDemux demux = {};
  demux.m_allStreamsSameTimeFraming = 1;
  demux.m_numProgram = 1;
  demux.m_numLayer[0] = 1;
  demux.m_linfo[0][0].m_frameLengthType = 0;
  demux.m_audioMuxLengthBytes = 4;

  BitWriter writer = MakeByteStream({0x02});
  FDK_BITSTREAM bs = writer.MakeBitstream();
  EXPECT_EQ(CLatmDemux_ReadPayloadLengthInfo(&bs, &demux), TRANSPORTDEC_OK);
  EXPECT_EQ(CLatmDemux_GetFrameLengthInBits(&demux, 0, 0), 16U);

  demux.m_audioMuxLengthBytes = 1;
  writer = MakeByteStream({0x02});
  bs = writer.MakeBitstream();
  EXPECT_EQ(CLatmDemux_ReadPayloadLengthInfo(&bs, &demux),
            TRANSPORTDEC_PARSE_ERROR);

  demux.m_allStreamsSameTimeFraming = 0;
  EXPECT_EQ(CLatmDemux_ReadPayloadLengthInfo(&bs, &demux),
            TRANSPORTDEC_PARSE_ERROR);
}

TEST(TpdecLatmHelpersTest, CLatmDemuxReadStreamMuxConfigRejectsEarlyInvalidStates) {
  int pfConfigFound = 0;
  CLatmDemux demux = {};
  FDK_BITSTREAM bs = {};

  {
    BitWriter writer;
    writer.Write(1, 1);
    writer.Write(1, 1);
    bs = writer.MakeBitstream();
    EXPECT_EQ(CLatmDemux_ReadStreamMuxConfig(&bs, &demux, nullptr, nullptr,
                                             &pfConfigFound, 0, 0),
              TRANSPORTDEC_UNSUPPORTED_FORMAT);
  }

  {
    BitWriter writer;
    writer.Write(0, 1);
    writer.Write(1, 1);
    writer.Write(0, 6);
    writer.Write(0xF, 4);
    bs = writer.MakeBitstream();
    EXPECT_EQ(CLatmDemux_ReadStreamMuxConfig(&bs, &demux, nullptr, nullptr,
                                             &pfConfigFound, 0, 0),
              TRANSPORTDEC_UNSUPPORTED_FORMAT);
  }

}

TEST(TpdecLatmHelpersTest, CLatmDemuxReadRejectsShortHeaders) {
  BitWriter writer;
  writer.Write(0, MIN_LATM_HEADERLENGTH - 1);
  FDK_BITSTREAM bs = writer.MakeBitstream();
  CLatmDemux demux = {};
  int pfConfigFound = 0;

  EXPECT_EQ(CLatmDemux_Read(&bs, &demux, TT_MP4_LATM_MCP0, nullptr, nullptr,
                            &pfConfigFound, 0),
            TRANSPORTDEC_NOT_ENOUGH_BITS);
}

TEST(TpdecLatmHelpersTest, CLatmDemuxGettersReturnStoredValuesAndBoundsDefaults) {
  CLatmDemux demux = {};
  demux.m_numProgram = 1;
  demux.m_numLayer[0] = 1;
  demux.m_noSubFrames = 3;
  demux.m_otherDataPresent = 1;
  demux.m_otherDataLength = 48;
  demux.m_linfo[0][0].m_frameLengthInBits = 144;

  EXPECT_EQ(CLatmDemux_GetFrameLengthInBits(&demux, 0, 0), 144U);
  EXPECT_EQ(CLatmDemux_GetFrameLengthInBits(&demux, 1, 0), 0U);
  EXPECT_EQ(CLatmDemux_GetFrameLengthInBits(&demux, 0, 1), 0U);
  EXPECT_EQ(CLatmDemux_GetOtherDataPresentFlag(&demux), 1U);
  EXPECT_EQ(CLatmDemux_GetOtherDataLength(&demux), 48U);
  EXPECT_EQ(CLatmDemux_GetNrOfSubFrames(&demux), 3U);
  EXPECT_EQ(CLatmDemux_GetNrOfLayers(&demux, 0), 1U);
  EXPECT_EQ(CLatmDemux_GetNrOfLayers(&demux, 1), 0U);
}
