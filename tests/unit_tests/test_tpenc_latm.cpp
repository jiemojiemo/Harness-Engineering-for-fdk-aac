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

}  // namespace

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

TEST(LatmCountTotalBitDemandHeaderTest, CountsFixAndVarHeaderForLatmMcP0) {
  LATM_STREAM hAss = MakeLatmStream();

  EXPECT_EQ(transportEnc_LatmCountTotalBitDemandHeader_for_test(&hAss, 0), 10u);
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
