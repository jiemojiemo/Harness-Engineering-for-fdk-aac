#include <array>

#include <gtest/gtest.h>

#define _decodeHuffmanCW _decodeHuffmanCW_for_test
#define drcDec_readUniDrc drcDec_readUniDrc_for_test
#define drcDec_readUniDrcGain drcDec_readUniDrcGain_for_test
#define drcDec_readUniDrcConfig drcDec_readUniDrcConfig_for_test
#define drcDec_readLoudnessInfoSet drcDec_readLoudnessInfoSet_for_test
#include "../../libDRCdec/src/drcDec_reader.cpp"
#undef _decodeHuffmanCW
#undef drcDec_readUniDrc
#undef drcDec_readUniDrcGain
#undef drcDec_readUniDrcConfig
#undef drcDec_readLoudnessInfoSet

namespace {

struct BitstreamHarness {
  std::array<UCHAR, 512> buffer = {};
  FDK_BITSTREAM writer = {};
  FDK_BITSTREAM reader = {};

  BitstreamHarness() {
    FDKinitBitStream(&writer, buffer.data(), buffer.size(), 0, BS_WRITER);
  }

  void Write(UINT value, UINT bits) { FDKwriteBits(&writer, value, bits); }

  void WriteZeros(UINT bits) {
    for (UINT i = 0; i < bits; ++i) {
      Write(0, 1);
    }
  }

  HANDLE_FDK_BITSTREAM ResetReader() {
    FDKinitBitStream(&reader, buffer.data(), buffer.size(), FDKgetValidBits(&writer),
                     BS_READER);
    return &reader;
  }
};

TEST(DrcDecReaderHelpersTest, ReturnsMinimumCodewordLengthForNodeCounts) {
  EXPECT_EQ(_getZ(1), 1);
  EXPECT_EQ(_getZ(2), 2);
  EXPECT_EQ(_getZ(3), 3);
  EXPECT_EQ(_getZ(8), 4);
}

TEST(DrcDecReaderHelpersTest, UsesExplicitOrDefaultTimeDeltaMinimum) {
  GAIN_SET gainSet = {};
  gainSet.timeDeltaMinPresent = 0;
  gainSet.timeDeltaMin = 7;

  EXPECT_EQ(_getTimeDeltaMin(&gainSet, 11), 11);

  gainSet.timeDeltaMinPresent = 1;
  EXPECT_EQ(_getTimeDeltaMin(&gainSet, 11), 7);
}

TEST(DrcDecReaderHelpersTest, ReportsDifferenceAndUpdatesAssignedUcharValue) {
  UCHAR value = 3;

  EXPECT_EQ(_compAssign(&value, static_cast<UCHAR>(3)), 0);
  EXPECT_EQ(value, 3);

  EXPECT_EQ(_compAssign(&value, static_cast<UCHAR>(9)), 1);
  EXPECT_EQ(value, 9);
}

TEST(DrcDecReaderHelpersTest, ReportsDifferenceAndUpdatesAssignedUlongValue) {
  ULONG value = 17;

  EXPECT_EQ(_compAssign(&value, static_cast<ULONG>(17)), 0);
  EXPECT_EQ(value, 17u);

  EXPECT_EQ(_compAssign(&value, static_cast<ULONG>(29)), 1);
  EXPECT_EQ(value, 29u);
}

TEST(DrcDecReaderHelpersTest, DecodesHuffmanCodewordByWalkingTreeBits) {
  static const SCHAR huffman[][2] = {
      {1, -61},
      {-63, -64},
  };
  BitstreamHarness harness;
  harness.Write(0b0, 1);

  HANDLE_FDK_BITSTREAM reader = harness.ResetReader();

  EXPECT_EQ(_decodeHuffmanCW_for_test(huffman, reader), 1);
}

TEST(DrcDecReaderHelpersTest, DecodesGainInitialForEachCodingProfile) {
  {
    BitstreamHarness harness;
    harness.Write(1, 1);
    harness.Write(0x12, 8);

    HANDLE_FDK_BITSTREAM reader = harness.ResetReader();
    EXPECT_EQ(_decodeGainInitial(reader, GCP_REGULAR),
              static_cast<FIXP_SGL>(-(0x12 << (FRACT_BITS - 1 - 3 - 7))));
  }

  {
    BitstreamHarness harness;
    harness.Write(0, 1);

    HANDLE_FDK_BITSTREAM reader = harness.ResetReader();
    EXPECT_EQ(_decodeGainInitial(reader, GCP_FADING), static_cast<FIXP_SGL>(0));
  }

  {
    BitstreamHarness harness;
    harness.Write(1, 1);
    harness.Write(0x15, 10);

    HANDLE_FDK_BITSTREAM reader = harness.ResetReader();
    EXPECT_EQ(_decodeGainInitial(reader, GCP_FADING),
              static_cast<FIXP_SGL>(-((0x15 + 1) << (FRACT_BITS - 1 - 3 - 7))));
  }

  {
    BitstreamHarness harness;
    harness.Write(0, 1);

    HANDLE_FDK_BITSTREAM reader = harness.ResetReader();
    EXPECT_EQ(_decodeGainInitial(reader, GCP_CLIPPING_DUCKING),
              static_cast<FIXP_SGL>(0));
  }

  {
    BitstreamHarness harness;
    harness.Write(1, 1);
    harness.Write(0x22, 8);

    HANDLE_FDK_BITSTREAM reader = harness.ResetReader();
    EXPECT_EQ(
        _decodeGainInitial(reader, GCP_CLIPPING_DUCKING),
        static_cast<FIXP_SGL>(-((0x22 + 1) << (FRACT_BITS - 1 - 3 - 7))));
  }

  {
    BitstreamHarness harness;
    HANDLE_FDK_BITSTREAM reader = harness.ResetReader();
    EXPECT_EQ(_decodeGainInitial(reader, GCP_CONSTANT), static_cast<FIXP_SGL>(0));
  }
}

TEST(DrcDecReaderHelpersTest, DecodesNodeCountUntilEndMarkerOrLimit) {
  {
    BitstreamHarness harness;
    harness.Write(1, 1);

    HANDLE_FDK_BITSTREAM reader = harness.ResetReader();
    EXPECT_EQ(_decodeNNodes(reader), 1);
  }

  {
    BitstreamHarness harness;
    harness.Write(0, 1);
    harness.Write(0, 1);
    harness.Write(1, 1);

    HANDLE_FDK_BITSTREAM reader = harness.ResetReader();
    EXPECT_EQ(_decodeNNodes(reader), 3);
  }

  {
    BitstreamHarness harness;
    for (int i = 0; i < 127; ++i) {
      harness.Write(0, 1);
    }

    HANDLE_FDK_BITSTREAM reader = harness.ResetReader();
    EXPECT_EQ(_decodeNNodes(reader), 128);
  }
}

TEST(DrcDecReaderHelpersTest, DecodesGainsAndLeavesOverflowNodesUntouched) {
  std::array<GAIN_NODE, 17> nodes = {};
  for (auto& node : nodes) {
    node.gainDb = 12345;
  }

  {
    BitstreamHarness harness;
    harness.Write(0, 1);
    harness.Write(4, 8);
    harness.WriteZeros(64);

    HANDLE_FDK_BITSTREAM reader = harness.ResetReader();
    _decodeGains(reader, GCP_REGULAR, 2, nodes.data());

    EXPECT_EQ(nodes[0].gainDb,
              static_cast<FIXP_SGL>(4 << (FRACT_BITS - 1 - 3 - 7)));
    EXPECT_NE(nodes[1].gainDb, static_cast<FIXP_SGL>(12345));
  }

  {
    for (auto& node : nodes) {
      node.gainDb = 12345;
    }
    BitstreamHarness harness;
    harness.Write(1, 1);
    harness.Write(2, 8);
    harness.WriteZeros(512);

    HANDLE_FDK_BITSTREAM reader = harness.ResetReader();
    _decodeGains(reader, GCP_CLIPPING_DUCKING, nodes.size(), nodes.data());

    EXPECT_EQ(nodes[0].gainDb,
              static_cast<FIXP_SGL>(-((2 + 1) << (FRACT_BITS - 1 - 3 - 7))));
    EXPECT_EQ(nodes[16].gainDb, static_cast<FIXP_SGL>(12345));
  }
}

TEST(DrcDecReaderHelpersTest, DecodesTimeDeltasForAllPrefixes) {
  {
    BitstreamHarness harness;
    harness.Write(0b00, 2);

    HANDLE_FDK_BITSTREAM reader = harness.ResetReader();
    EXPECT_EQ(_decodeTimeDelta(reader, 5), 1);
  }

  {
    BitstreamHarness harness;
    harness.Write(0b01, 2);
    harness.Write(0b10, 2);

    HANDLE_FDK_BITSTREAM reader = harness.ResetReader();
    EXPECT_EQ(_decodeTimeDelta(reader, 5), 4);
  }

  {
    BitstreamHarness harness;
    harness.Write(0b10, 2);
    harness.Write(0b101, 3);

    HANDLE_FDK_BITSTREAM reader = harness.ResetReader();
    EXPECT_EQ(_decodeTimeDelta(reader, 5), 11);
  }

  {
    BitstreamHarness harness;
    harness.Write(0b11, 2);
    harness.Write(0b00101, 5);

    HANDLE_FDK_BITSTREAM reader = harness.ResetReader();
    EXPECT_EQ(_decodeTimeDelta(reader, 5), 19);
  }
}

TEST(DrcDecReaderHelpersTest, DecodesTimesForReservoirAndOpenEndedFrames) {
  std::array<GAIN_NODE, 4> nodes = {};

  {
    BitstreamHarness harness;
    harness.Write(0b00, 2);
    harness.Write(0b00, 2);

    HANDLE_FDK_BITSTREAM reader = harness.ResetReader();
    _decodeTimes(reader, 10, 12, 1, 0, 2, 3, nodes.data());

    EXPECT_EQ(nodes[0].time, 10);
    EXPECT_EQ(nodes[1].time, 12);
    EXPECT_EQ(nodes[2].time, 20);
  }

  nodes = {};
  {
    BitstreamHarness harness;
    harness.Write(0, 1);
    harness.Write(0b00, 2);
    harness.Write(0b01, 2);
    harness.Write(0b10, 2);

    HANDLE_FDK_BITSTREAM reader = harness.ResetReader();
    _decodeTimes(reader, 5, 40, 0, 0, 2, 2, nodes.data());

    EXPECT_EQ(nodes[0].time, 5);
    EXPECT_EQ(nodes[1].time, 25);
  }
}

TEST(DrcDecReaderHelpersTest, ReadsSlopeSteepnessOnlyForSplineInterpolation) {
  GAIN_NODE nodes[3] = {};

  {
    BitstreamHarness harness;
    harness.Write(0, 32);

    HANDLE_FDK_BITSTREAM reader = harness.ResetReader();
    const UINT initialBits = FDKgetValidBits(reader);
    _decodeSlopes(reader, GIT_SPLINE, 3, nodes);
    EXPECT_LT(FDKgetValidBits(reader), initialBits);
  }

  {
    BitstreamHarness harness;
    harness.Write(0, 32);

    HANDLE_FDK_BITSTREAM reader = harness.ResetReader();
    const UINT initialBits = FDKgetValidBits(reader);
    _decodeSlopes(reader, GIT_LINEAR, 3, nodes);
    EXPECT_EQ(FDKgetValidBits(reader), initialBits);
  }
}

TEST(DrcDecReaderHelpersTest, ReadsConstantGainSequenceWithoutBitstreamNodes) {
  GAIN_SET gainSet = {};
  gainSet.gainCodingProfile = GCP_CONSTANT;
  UCHAR nNodes = 0;
  GAIN_NODE nodes[16] = {};

  BitstreamHarness harness;
  HANDLE_FDK_BITSTREAM reader = harness.ResetReader();

  _readDrcGainSequence(reader, &gainSet, 64, 4, &nNodes, nodes);

  EXPECT_EQ(nNodes, 1);
  EXPECT_EQ(nodes[0].time, 63);
  EXPECT_EQ(nodes[0].gainDb, static_cast<FIXP_SGL>(0));
}

TEST(DrcDecReaderGainTest, RejectsNullGainAndMissingSelectedCoefficients) {
  UNI_DRC_CONFIG config = {};
  UNI_DRC_GAIN gain = {};
  gain.status = 1;
  BitstreamHarness harness;
  HANDLE_FDK_BITSTREAM reader = harness.ResetReader();

  EXPECT_EQ(drcDec_readUniDrcGain_for_test(reader, &config, 64, 4, nullptr),
            DE_NOT_OK);

  reader = harness.ResetReader();
  EXPECT_EQ(drcDec_readUniDrcGain_for_test(reader, &config, 64, 4, &gain),
            DE_OK);
  EXPECT_EQ(gain.status, 0);
}

TEST(DrcDecReaderGainTest, ReadsConstantSequenceAndSkipsUnknownExtension) {
  UNI_DRC_CONFIG config = {};
  config.drcCoefficientsUniDrcCount = 1;
  DRC_COEFFICIENTS_UNI_DRC& coef = config.drcCoefficientsUniDrc[0];
  coef.drcLocation = LOCATION_SELECTED;
  coef.gainSequenceCount = 1;
  coef.gainSetCount = 1;
  coef.gainSetIndexForGainSequence[0] = 0;
  coef.gainSet[0].gainCodingProfile = GCP_CONSTANT;

  BitstreamHarness harness;
  harness.Write(1, 1);
  harness.Write(2, 4);
  harness.Write(0, 3);
  harness.Write(2, 4);
  harness.Write(0, 3);
  harness.Write(0, 4);

  UNI_DRC_GAIN gain = {};
  HANDLE_FDK_BITSTREAM reader = harness.ResetReader();

  EXPECT_EQ(drcDec_readUniDrcGain_for_test(reader, &config, 32, 4, &gain),
            DE_OK);
  EXPECT_EQ(gain.status, 1);
  EXPECT_EQ(gain.nNodes[0], 1);
  EXPECT_EQ(gain.gainNode[0][0].time, 31);
  EXPECT_EQ(gain.uniDrcGainExtPresent, 1);
  EXPECT_EQ(gain.uniDrcGainExtension.uniDrcGainExtType[0], 2);
  EXPECT_EQ(gain.uniDrcGainExtension.extBitSize[0], 3u);
}

TEST(DrcDecReaderGainTest, RejectsInvalidGainSequenceIndex) {
  UNI_DRC_CONFIG config = {};
  config.drcCoefficientsUniDrcCount = 1;
  DRC_COEFFICIENTS_UNI_DRC& coef = config.drcCoefficientsUniDrc[0];
  coef.drcLocation = LOCATION_SELECTED;
  coef.gainSequenceCount = 1;
  coef.gainSetCount = 1;
  coef.gainSetIndexForGainSequence[0] = 12;

  UNI_DRC_GAIN gain = {};
  BitstreamHarness harness;
  HANDLE_FDK_BITSTREAM reader = harness.ResetReader();

  EXPECT_EQ(drcDec_readUniDrcGain_for_test(reader, &config, 32, 4, &gain),
            DE_NOT_OK);
}

TEST(DrcDecReaderConfigTest, ReadsMinimalConfigWithExplicitChannelLayout) {
  BitstreamHarness harness;
  harness.Write(1, 1);
  harness.Write(47000, 18);
  harness.Write(0, 7);
  harness.Write(0, 1);
  harness.Write(0, 3);
  harness.Write(0, 6);
  harness.Write(2, 7);
  harness.Write(1, 1);
  harness.Write(0, 8);
  harness.Write(1, 7);
  harness.Write(2, 7);
  harness.Write(0, 1);

  UNI_DRC_CONFIG config = {};
  HANDLE_FDK_BITSTREAM reader = harness.ResetReader();

  EXPECT_EQ(drcDec_readUniDrcConfig_for_test(reader, &config), DE_OK);
  EXPECT_EQ(config.sampleRatePresent, 1);
  EXPECT_EQ(config.sampleRate, 48000u);
  EXPECT_EQ(config.channelLayout.baseChannelCount, 2);
  EXPECT_EQ(config.channelLayout.layoutSignalingPresent, 1);
  EXPECT_EQ(config.channelLayout.speakerPosition[0], 1);
  EXPECT_EQ(config.channelLayout.speakerPosition[1], 2);
  EXPECT_EQ(config.diff, 1);
}

TEST(DrcDecReaderConfigTest, RejectsNullAndInvalidChannelLayout) {
  BitstreamHarness harness;
  harness.Write(0, 1);
  harness.Write(0, 7);
  harness.Write(0, 1);
  harness.Write(0, 3);
  harness.Write(0, 6);
  harness.Write(9, 7);

  HANDLE_FDK_BITSTREAM reader = harness.ResetReader();

  EXPECT_EQ(drcDec_readUniDrcConfig_for_test(reader, nullptr), DE_NOT_OK);

  UNI_DRC_CONFIG config = {};
  reader = harness.ResetReader();
  EXPECT_EQ(drcDec_readUniDrcConfig_for_test(reader, &config), DE_NOT_OK);
}

TEST(DrcDecReaderLoudnessTest, DecodesMethodValuesAndRejectsInvalidDefinition) {
  FIXP_DBL value = 0;

  for (int sample : {0, 100, 150, 220}) {
    BitstreamHarness harness;
    harness.Write(sample, 8);
    HANDLE_FDK_BITSTREAM reader = harness.ResetReader();
    EXPECT_EQ(_decodeMethodValue(reader, MD_LOUDNESS_RANGE, &value, 0), DE_OK);
  }

  {
    BitstreamHarness harness;
    harness.Write(7, 5);
    HANDLE_FDK_BITSTREAM reader = harness.ResetReader();
    EXPECT_EQ(_decodeMethodValue(reader, MD_MIXING_LEVEL, &value, 0), DE_OK);
  }

  {
    BitstreamHarness harness;
    harness.Write(33, 8);
    HANDLE_FDK_BITSTREAM reader = harness.ResetReader();
    EXPECT_EQ(_decodeMethodValue(reader, MD_MIXING_LEVEL, &value, 1), DE_OK);
  }

  {
    BitstreamHarness harness;
    harness.Write(2, 2);
    HANDLE_FDK_BITSTREAM reader = harness.ResetReader();
    EXPECT_EQ(_decodeMethodValue(reader, MD_ROOM_TYPE, &value, 0), DE_OK);
  }

  {
    BitstreamHarness harness;
    harness.Write(200, 8);
    HANDLE_FDK_BITSTREAM reader = harness.ResetReader();
    EXPECT_EQ(_decodeMethodValue(reader, MD_SHORT_TERM_LOUDNESS, &value, 0),
              DE_OK);
  }

  {
    BitstreamHarness harness;
    HANDLE_FDK_BITSTREAM reader = harness.ResetReader();
    EXPECT_EQ(_decodeMethodValue(reader, 15, &value, 0), DE_NOT_OK);
  }
}

TEST(DrcDecReaderLoudnessTest, ReadsLoudnessInfoSetWithMeasurements) {
  BitstreamHarness harness;
  harness.Write(1, 6);
  harness.Write(1, 6);

  harness.Write(3, 6);
  harness.Write(0, 7);
  harness.Write(1, 1);
  harness.Write(0, 12);
  harness.Write(1, 1);
  harness.Write(5, 12);
  harness.Write(2, 4);
  harness.Write(3, 2);
  harness.Write(1, 4);
  harness.Write(MD_PROGRAM_LOUDNESS, 4);
  harness.Write(10, 8);
  harness.Write(1, 4);
  harness.Write(2, 2);

  harness.Write(4, 6);
  harness.Write(0, 7);
  harness.Write(0, 1);
  harness.Write(0, 1);
  harness.Write(0, 4);

  harness.Write(0, 1);

  LOUDNESS_INFO_SET loudness = {};
  HANDLE_FDK_BITSTREAM reader = harness.ResetReader();

  EXPECT_EQ(drcDec_readLoudnessInfoSet_for_test(reader, &loudness), DE_OK);
  EXPECT_EQ(loudness.loudnessInfoAlbumCount, 1);
  EXPECT_EQ(loudness.loudnessInfoCount, 1);
  EXPECT_EQ(loudness.loudnessInfoAlbum[0].drcSetId, 3);
  EXPECT_EQ(loudness.loudnessInfoAlbum[0].samplePeakLevelPresent, 0);
  EXPECT_EQ(loudness.loudnessInfoAlbum[0].truePeakLevelPresent, 1);
  EXPECT_EQ(loudness.loudnessInfoAlbum[0].measurementCount, 1);
  EXPECT_EQ(loudness.loudnessInfoAlbum[0].loudnessMeasurement[0].methodDefinition,
            MD_PROGRAM_LOUDNESS);
  EXPECT_EQ(loudness.diff, 1);

  reader = harness.ResetReader();
  EXPECT_EQ(drcDec_readLoudnessInfoSet_for_test(reader, nullptr), DE_NOT_OK);
}

}  // namespace
