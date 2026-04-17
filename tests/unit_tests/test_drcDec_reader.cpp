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
  std::array<UCHAR, 32> buffer = {};
  FDK_BITSTREAM writer = {};
  FDK_BITSTREAM reader = {};

  BitstreamHarness() {
    FDKinitBitStream(&writer, buffer.data(), buffer.size(), 0, BS_WRITER);
  }

  void Write(UINT value, UINT bits) { FDKwriteBits(&writer, value, bits); }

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

}  // namespace
