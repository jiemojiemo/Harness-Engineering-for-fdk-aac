#include <array>

#include <gtest/gtest.h>

#define CreateStreamMuxConfig CreateStreamMuxConfig_for_test
#define transportEnc_LatmAddOtherDataBits \
  transportEnc_LatmAddOtherDataBits_for_test
#define transportEnc_LatmAdjustSubframeBits \
  transportEnc_LatmAdjustSubframeBits_for_test
#define transportEnc_LatmCountTotalBitDemandHeader \
  transportEnc_LatmCountTotalBitDemandHeader_for_test
#define transportEnc_LatmGetFrame transportEnc_LatmGetFrame_for_test
#define transportEnc_Latm_Init transportEnc_Latm_Init_for_test
#define transportEnc_LatmWrite transportEnc_LatmWrite_for_test
#define transportEnc_LatmSetNrOfSubframes \
  transportEnc_LatmSetNrOfSubframes_for_test
#include "../../libMpegTPEnc/src/tpenc_latm.cpp"

#undef CreateStreamMuxConfig
#undef transportEnc_LatmAddOtherDataBits
#undef transportEnc_LatmAdjustSubframeBits
#undef transportEnc_LatmCountTotalBitDemandHeader
#undef transportEnc_LatmGetFrame
#undef transportEnc_Latm_Init
#undef transportEnc_LatmWrite
#undef transportEnc_LatmSetNrOfSubframes

namespace {

struct BitstreamHarness {
  std::array<UCHAR, 128> buffer = {};
  FDK_BITSTREAM writer = {};

  BitstreamHarness() {
    FDKinitBitStream(&writer, buffer.data(), buffer.size(), 0, BS_WRITER);
  }
};

LATM_STREAM MakeLatmStream() {
  LATM_STREAM hAss = {};
  hAss.tt = TT_MP4_LATM_MCP0;
  hAss.noProgram = 1;
  hAss.noLayer[0] = 1;
  hAss.m_linfo[0][0].streamID = 0;
  hAss.m_linfo[0][0].frameLengthType = 1;
  hAss.m_linfo[0][0].frameLengthBits = 0;
  hAss.m_linfo[0][0].varFrameLengthTable[0] = 0;
  hAss.allStreamsSameTimeFraming = 1;
  hAss.otherDataLenBits = 8;
  return hAss;
}

CODER_CONFIG MakeAacConfig() {
  CODER_CONFIG config = {};
  config.aot = AOT_AAC_LC;
  config.channelMode = MODE_1;
  config.samplingRate = 48000;
  config.samplesPerFrame = 1024;
  config.noChannels = 1;
  config.bitsFrame = 128;
  config.nSubFrames = 1;
  config.headerPeriod = 8;
  return config;
}

}  // namespace

TEST(LatmWriteValueTest, UsesSmallestByteCountForEncodedValues) {
  BitstreamHarness harness;

  EXPECT_EQ(transportEnc_LatmWriteValue(&harness.writer, 0x7f), 10u);
  EXPECT_EQ(transportEnc_LatmWriteValue(&harness.writer, 0x1234), 18u);
  EXPECT_EQ(transportEnc_LatmWriteValue(&harness.writer, 0x123456), 26u);
  EXPECT_EQ(transportEnc_LatmWriteValue(&harness.writer, 0x12345678), 34u);
  EXPECT_EQ(FDKgetValidBits(&harness.writer), 88u);
}

TEST(LatmAddOtherDataBitsTest, AcceptsAlignedPayloadAndUpdatesMuxConfigBits) {
  LATM_STREAM hAss = {};
  hAss.tt = TT_MP4_LATM_MCP0;

  EXPECT_EQ(transportEnc_LatmAddOtherDataBits_for_test(&hAss, 16), 0);
  EXPECT_EQ(hAss.otherDataLenBits, 16);
  EXPECT_EQ(hAss.streamMuxConfigBits, 0u);

  hAss.tt = TT_MP4_LATM_MCP1;
  hAss.otherDataLenBits = 0;
  hAss.streamMuxConfigBits = 0;

  EXPECT_EQ(transportEnc_LatmAddOtherDataBits_for_test(&hAss, 16), 0);
  EXPECT_EQ(hAss.otherDataLenBits, 7);
  EXPECT_EQ(hAss.streamMuxConfigBits, 9u);
}

TEST(LatmAddOtherDataBitsTest, RejectsRepeatedOrUnalignedPayloads) {
  LATM_STREAM hAss = {};

  EXPECT_EQ(transportEnc_LatmAddOtherDataBits_for_test(&hAss, 7),
            TRANSPORTENC_UNKOWN_ERROR);
  hAss.otherDataLenBits = 8;
  EXPECT_EQ(transportEnc_LatmAddOtherDataBits_for_test(&hAss, 8),
            TRANSPORTENC_UNKOWN_ERROR);
}

TEST(LatmAdjustSubframeBitsTest, SubtractsStartAndAddsFirstSubframePadding) {
  LATM_STREAM hAss = {};
  hAss.latmSubframeStart = 12;
  hAss.subFrameCnt = 0;
  hAss.otherDataLenBits = 8;
  hAss.fillBits = 4;

  int bits = 100;
  transportEnc_LatmAdjustSubframeBits_for_test(&hAss, &bits);

  EXPECT_EQ(bits, 100);
}

TEST(LatmPayloadLengthInfoTest, RejectsNonByteAlignedAccessUnits) {
  BitstreamHarness harness;

  EXPECT_EQ(WriteAuPayloadLengthInfo(&harness.writer, 9),
            TRANSPORTENC_INVALID_AU_LENGTH);
  EXPECT_EQ(FDKgetValidBits(&harness.writer), 0u);
}

TEST(LatmPayloadLengthInfoTest, EmitsContinuationBytesForLongAccessUnits) {
  BitstreamHarness harness;

  EXPECT_EQ(WriteAuPayloadLengthInfo(&harness.writer, (255 + 2) * 8),
            TRANSPORTENC_OK);
  EXPECT_EQ(FDKgetValidBits(&harness.writer), 16u);
}

TEST(LatmCountTotalBitDemandHeaderTest, CountsFixAndVarHeaderForLatmMcP0) {
  LATM_STREAM hAss = MakeLatmStream();

  EXPECT_EQ(transportEnc_LatmCountTotalBitDemandHeader_for_test(&hAss, 0), 10u);
}

TEST(LatmCountFixBitDemandHeaderTest, CountsLoasSyncSetupAndAlignmentBits) {
  LATM_STREAM hAss = MakeLatmStream();
  hAss.tt = TT_MP4_LOAS;
  hAss.muxConfigPeriod = 8;
  hAss.latmFrameCounter = 0;
  hAss.streamMuxConfigBits = 23;
  hAss.otherDataLenBits = 8;

  EXPECT_EQ(transportEnc_LatmCountFixBitDemandHeader(&hAss), 56u);
  EXPECT_EQ(hAss.fillBits, 0);
}

TEST(LatmCountFixBitDemandHeaderTest, SkipsFixedHeaderAfterFirstSubframe) {
  LATM_STREAM hAss = MakeLatmStream();
  hAss.subFrameCnt = 1;

  EXPECT_EQ(transportEnc_LatmCountFixBitDemandHeader(&hAss), 0u);
}

TEST(LatmCountVarBitDemandHeaderTest, CountsEscapedLengthForSameTimeFraming) {
  LATM_STREAM hAss = MakeLatmStream();
  hAss.m_linfo[0][0].frameLengthType = 0;

  EXPECT_EQ(transportEnc_LatmCountVarBitDemandHeader(&hAss, 2048), 16u);
}

TEST(LatmCountVarBitDemandHeaderTest, CountsFixedLengthTypesForSameTimeFraming) {
  LATM_STREAM hAss = MakeLatmStream();
  hAss.m_linfo[0][0].frameLengthType = 4;

  EXPECT_EQ(transportEnc_LatmCountVarBitDemandHeader(&hAss, 128), 2u);
}

TEST(LatmCountVarBitDemandHeaderTest, RejectsUnsupportedFrameLengthTypes) {
  LATM_STREAM hAss = MakeLatmStream();
  hAss.m_linfo[0][0].frameLengthType = 2;

  EXPECT_EQ(transportEnc_LatmCountVarBitDemandHeader(&hAss, 128), 0u);
}

TEST(LatmCountVarBitDemandHeaderTest, CountsSimpleSequenceWhenStreamsDiffer) {
  LATM_STREAM hAss = MakeLatmStream();
  hAss.allStreamsSameTimeFraming = 0;
  hAss.m_linfo[0][0].frameLengthType = 0;

  EXPECT_EQ(transportEnc_LatmCountVarBitDemandHeader(&hAss, 2048), 28u);
  EXPECT_EQ(hAss.varStreamCnt, 1);
}

TEST(LatmCountTotalBitDemandHeaderTest, ReturnsZeroForUnsupportedTransportType) {
  LATM_STREAM hAss = MakeLatmStream();
  hAss.tt = static_cast<TRANSPORT_TYPE>(99);

  EXPECT_EQ(transportEnc_LatmCountTotalBitDemandHeader_for_test(&hAss, 1024), 0u);
}

TEST(LatmSetSubframesTest, RejectsOutOfRangeCountsAndAppliesImmediateUpdate) {
  LATM_STREAM hAss = {};

  EXPECT_EQ(transportEnc_LatmSetNrOfSubframes_for_test(&hAss, 0),
            TRANSPORTENC_LATM_INVALID_NR_OF_SUBFRAMES);
  EXPECT_EQ(transportEnc_LatmSetNrOfSubframes_for_test(&hAss, 3),
            TRANSPORTENC_LATM_INVALID_NR_OF_SUBFRAMES);

  hAss.subFrameCnt = 0;
  hAss.latmFrameCounter = 0;
  EXPECT_EQ(transportEnc_LatmSetNrOfSubframes_for_test(&hAss, 2), 0);
  EXPECT_EQ(hAss.noSubframes_next, 2);
  EXPECT_EQ(hAss.noSubframes, 2);
}

TEST(LatmSetSubframesTest, DefersUpdateUntilNextMuxConfigAfterStart) {
  LATM_STREAM hAss = {};
  hAss.subFrameCnt = 1;
  hAss.latmFrameCounter = 0;
  hAss.noSubframes = 1;

  EXPECT_EQ(transportEnc_LatmSetNrOfSubframes_for_test(&hAss, 2), 0);
  EXPECT_EQ(hAss.noSubframes_next, 2);
  EXPECT_EQ(hAss.noSubframes, 1);
}

TEST(LatmSameTimeFramingTest, AcceptsSingleConfiguredLayer) {
  CODER_CONFIG config = MakeAacConfig();
  LATM_STREAM hAss = {};
  hAss.config[0][0] = &config;
  UCHAR noLayer[LATM_MAX_PROGRAMS] = {};

  EXPECT_EQ(allStreamsSameTimeFraming(&hAss, 1, noLayer), 1);
  EXPECT_EQ(noLayer[0], 1);
}

TEST(LatmInitStreamTest, RejectsNullHandle) {
  EXPECT_EQ(transportEnc_InitLatmStream(nullptr, 0, 8, 0, TT_MP4_LATM_MCP0),
            TRANSPORTENC_INVALID_PARAMETER);
}

TEST(LatmInitStreamTest, InitializesCountersAndMuxState) {
  CODER_CONFIG config = MakeAacConfig();
  LATM_STREAM hAss = {};
  hAss.config[0][0] = &config;

  EXPECT_EQ(transportEnc_InitLatmStream(&hAss, 1, 4, 1, TT_MP4_LOAS),
            TRANSPORTENC_OK);

  EXPECT_EQ(hAss.tt, TT_MP4_LOAS);
  EXPECT_EQ(hAss.noProgram, 1);
  EXPECT_EQ(hAss.audioMuxVersion, 1);
  EXPECT_EQ(hAss.fractDelayPresent, 1);
  EXPECT_EQ(hAss.varMode, LATMVAR_SIMPLE_SEQUENCE);
  EXPECT_EQ(hAss.noSubframes, DEFAULT_LATM_NR_OF_SUBFRAMES);
  EXPECT_EQ(hAss.muxConfigPeriod, 4);
}

TEST(LatmWriteAndGetFrameTest, WritesMcp0PayloadLengthAndCompletesFrame) {
  LATM_STREAM hAss = MakeLatmStream();
  hAss.noSubframes = 1;
  hAss.muxConfigPeriod = 0;
  BitstreamHarness harness;

  EXPECT_EQ(transportEnc_LatmWrite_for_test(&hAss, &harness.writer, 16, 0,
                                            nullptr),
            TRANSPORTENC_OK);

  int bytes = 0;
  EXPECT_EQ(transportEnc_LatmGetFrame_for_test(&hAss, &harness.writer, &bytes),
            TRANSPORTENC_OK);
  EXPECT_GT(bytes, 0);
  EXPECT_EQ(hAss.subFrameCnt, 0);
}

TEST(LatmWriteAndGetFrameTest, WritesLoasLengthWhenFrameCompletes) {
  LATM_STREAM hAss = MakeLatmStream();
  hAss.tt = TT_MP4_LOAS;
  hAss.noSubframes = 1;
  hAss.muxConfigPeriod = 0;
  BitstreamHarness harness;

  EXPECT_EQ(transportEnc_LatmWrite_for_test(&hAss, &harness.writer, 16, 0,
                                            nullptr),
            TRANSPORTENC_OK);

  int bytes = 0;
  EXPECT_EQ(transportEnc_LatmGetFrame_for_test(&hAss, &harness.writer, &bytes),
            TRANSPORTENC_OK);
  EXPECT_GT(bytes, 3);
  EXPECT_EQ(hAss.audioMuxLengthBytes, bytes - 3);
}
