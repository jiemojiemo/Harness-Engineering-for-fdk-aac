#include <array>

#include <gtest/gtest.h>

#include "nlc_dec.h"

#define EcDataPairDec EcDataPairDec_for_test
#define huff_dec_reshape huff_dec_reshape_for_test
#define sym_restoreIPD sym_restoreIPD_for_test
#include "../../libFDK/src/nlc_dec.cpp"
#undef sym_restoreIPD
#undef huff_dec_reshape
#undef EcDataPairDec

namespace {

struct BitstreamHarness {
  std::array<UCHAR, 32> buffer = {};
  FDK_BITSTREAM writer = {};
  FDK_BITSTREAM reader = {};

  BitstreamHarness() {
    FDKinitBitStream(&writer, buffer.data(), buffer.size(), 0, BS_WRITER);
  }

  void Write(ULONG value, UINT bits) { FDKwriteBits(&writer, value, bits); }

  HANDLE_FDK_BITSTREAM ResetReader() {
    FDKinitBitStream(&reader, buffer.data(), buffer.size(),
                     FDKgetValidBits(&writer), BS_READER);
    return &reader;
  }
};

}  // namespace

TEST(EcDataPairDecPcmTest, DecodesSingleIccVectorAtStartBand) {
  BitstreamHarness harness;
  harness.Write(1, 1);
  harness.Write(1, 2);
  harness.Write(2, 2);
  harness.Write(3, 2);
  SCHAR outData[5] = {42, 42, 42, 42, 42};
  SCHAR history[5] = {};

  const ERROR_t err =
      EcDataPairDec(SAC_DECODER, harness.ResetReader(), outData, nullptr,
                    history, t_ICC, 1, 3, 0, 1, 0);

  EXPECT_EQ(err, HUFFDEC_OK);
  EXPECT_EQ(outData[0], 42);
  EXPECT_EQ(outData[1], 1);
  EXPECT_EQ(outData[2], 2);
  EXPECT_EQ(outData[3], 3);
  EXPECT_EQ(outData[4], 42);
}

TEST(EcDataPairDecPcmTest, DecodesInterleavedCldPairWithQuantOffset) {
  BitstreamHarness harness;
  harness.Write(1, 1);
  harness.Write(8, 4);
  harness.Write(6, 4);
  harness.Write(9, 4);
  harness.Write(5, 4);
  SCHAR outData1[2] = {};
  SCHAR outData2[2] = {};
  SCHAR history[2] = {};

  const ERROR_t err =
      EcDataPairDec(SAC_DECODER, harness.ResetReader(), outData1, outData2,
                    history, t_CLD, 0, 2, 1, 1, 0);

  EXPECT_EQ(err, HUFFDEC_OK);
  EXPECT_EQ(outData1[0], 1);
  EXPECT_EQ(outData1[1], 2);
  EXPECT_EQ(outData2[0], -1);
  EXPECT_EQ(outData2[1], -2);
}

TEST(EcDataPairDecPcmTest, RejectsUnsupportedDataType) {
  BitstreamHarness harness;
  SCHAR outData[1] = {};
  SCHAR history[1] = {};

  const ERROR_t err =
      EcDataPairDec(SAC_DECODER, harness.ResetReader(), outData, nullptr,
                    history, t_DCLD, 0, 1, 0, 0, 0);

  EXPECT_EQ(err, HUFFDEC_NOTOK);
}

TEST(EcDataPairDecPcmTest, DecodesOldVectorWithSixteenLevelPcmCoding) {
  BitstreamHarness harness;
  harness.Write(1, 1);
  harness.Write(15, 4);
  harness.Write(8, 4);
  SCHAR outData[3] = {};
  SCHAR history[3] = {};

  const ERROR_t err =
      EcDataPairDec(SAC_DECODER, harness.ResetReader(), outData, nullptr,
                    history, t_OLD, 1, 2, 0, 0, 0);

  EXPECT_EQ(err, HUFFDEC_OK);
  EXPECT_EQ(outData[0], 0);
  EXPECT_EQ(outData[1], 15);
  EXPECT_EQ(outData[2], 8);
}

TEST(EcDataPairDecPcmTest, DecodesFineIpdVectorWithPcmCoding) {
  BitstreamHarness harness;
  harness.Write(1, 1);
  harness.Write(3, 4);
  harness.Write(12, 4);
  SCHAR outData[2] = {};
  SCHAR history[2] = {};

  const ERROR_t err =
      EcDataPairDec(SAC_DECODER, harness.ResetReader(), outData, nullptr,
                    history, t_IPD, 0, 2, 0, 0, 0);

  EXPECT_EQ(err, HUFFDEC_OK);
  EXPECT_EQ(outData[0], 3);
  EXPECT_EQ(outData[1], 12);
}

TEST(EcDataPairDecPcmTest, RejectsEnergyPcmQuantizerWithoutChunkLayout) {
  BitstreamHarness harness;
  harness.Write(1, 1);
  SCHAR outData[1] = {};
  SCHAR history[1] = {};

  const ERROR_t err =
      EcDataPairDec(SAC_DECODER, harness.ResetReader(), outData, nullptr,
                    history, t_NRG, 0, 1, 0, 1, 0);

  EXPECT_EQ(err, HUFFDEC_NOTOK);
}

TEST(SymRestoreIPDTest, KeepsRestoredPairWhenSymmetryBitIsZero) {
  BitstreamHarness harness;
  harness.Write(0, 1);
  SCHAR data[2] = {2, 1};

  const ERROR_t err = sym_restoreIPD(harness.ResetReader(), 3, data);

  EXPECT_EQ(err, HUFFDEC_OK);
  EXPECT_EQ(data[0], 3);
  EXPECT_EQ(data[1], 1);
}

TEST(SymRestoreIPDTest, SwapsRestoredPairWhenSymmetryBitIsSet) {
  BitstreamHarness harness;
  harness.Write(1, 1);
  SCHAR data[2] = {2, 1};

  const ERROR_t err = sym_restoreIPD(harness.ResetReader(), 3, data);

  EXPECT_EQ(err, HUFFDEC_OK);
  EXPECT_EQ(data[0], 1);
  EXPECT_EQ(data[1], 3);
}

TEST(SymRestoreIPDTest, FoldsSumAboveLavBeforeOptionalSwap) {
  BitstreamHarness harness;
  harness.Write(0, 1);
  SCHAR data[2] = {3, 2};

  const ERROR_t err = sym_restoreIPD(harness.ResetReader(), 3, data);

  EXPECT_EQ(err, HUFFDEC_OK);
  EXPECT_EQ(data[0], 2);
  EXPECT_EQ(data[1], -1);
}

TEST(NlcDecHelpersTest, ComputesIntegerLogarithmAsGroupedPcmBitWidth) {
  EXPECT_EQ(ilog2(0), 0);
  EXPECT_EQ(ilog2(1), 0);
  EXPECT_EQ(ilog2(2), 1);
  EXPECT_EQ(ilog2(8), 3);
  EXPECT_EQ(ilog2(9), 4);
}

TEST(NlcDecHelpersTest, AcceptsEverySupportedPcmLevelTable) {
  BitstreamHarness harness;
  SCHAR outData[1] = {};

  EXPECT_EQ(pcm_decode(harness.ResetReader(), outData, nullptr, 0, 0, 3),
            HUFFDEC_OK);
  EXPECT_EQ(pcm_decode(harness.ResetReader(), outData, nullptr, 0, 0, 7),
            HUFFDEC_OK);
  EXPECT_EQ(pcm_decode(harness.ResetReader(), outData, nullptr, 0, 0, 11),
            HUFFDEC_OK);
  EXPECT_EQ(pcm_decode(harness.ResetReader(), outData, nullptr, 0, 0, 13),
            HUFFDEC_OK);
  EXPECT_EQ(pcm_decode(harness.ResetReader(), outData, nullptr, 0, 0, 19),
            HUFFDEC_OK);
  EXPECT_EQ(pcm_decode(harness.ResetReader(), outData, nullptr, 0, 0, 25),
            HUFFDEC_OK);
  EXPECT_EQ(pcm_decode(harness.ResetReader(), outData, nullptr, 0, 0, 51),
            HUFFDEC_OK);
  EXPECT_EQ(pcm_decode(harness.ResetReader(), outData, nullptr, 0, 0, 5),
            HUFFDEC_NOTOK);
}

TEST(NlcDecHelpersTest, DecodesInterleavedPcmPairsByIndexParity) {
  BitstreamHarness harness;
  harness.Write(1, 2);
  harness.Write(2, 2);
  harness.Write(3, 2);
  harness.Write(0, 2);
  SCHAR outData1[2] = {};
  SCHAR outData2[2] = {};

  const ERROR_t err =
      pcm_decode(harness.ResetReader(), outData1, outData2, 0, 4, 4);

  EXPECT_EQ(err, HUFFDEC_OK);
  EXPECT_EQ(outData1[0], 1);
  EXPECT_EQ(outData1[1], 3);
  EXPECT_EQ(outData2[0], 2);
  EXPECT_EQ(outData2[1], 0);
}

TEST(NlcDecHelpersTest, RestoresSymmetricPairWithSignAndSwapBits) {
  BitstreamHarness harness;
  harness.Write(1, 1);
  harness.Write(1, 1);
  SCHAR data[2] = {2, 1};

  const ERROR_t err = sym_restore(harness.ResetReader(), 3, data);

  EXPECT_EQ(err, HUFFDEC_OK);
  EXPECT_EQ(data[0], -1);
  EXPECT_EQ(data[1], -3);
}

TEST(NlcDecHelpersTest, DecodesFrequencyDifferences) {
  const SCHAR diffData[4] = {3, -1, 2, 0};
  SCHAR outData[4] = {};

  diff_freq_decode(diffData, outData, 4);
  EXPECT_EQ(outData[0], 3);
  EXPECT_EQ(outData[1], 2);
  EXPECT_EQ(outData[2], 4);
  EXPECT_EQ(outData[3], 4);
}

TEST(NlcDecHelpersTest, DecodesBackwardTimeDifferences) {
  const SCHAR diffData[4] = {3, -1, 2, 0};
  const SCHAR previous[4] = {10, 10, 10, 10};
  SCHAR outData[4] = {};

  diff_time_decode_backwards(previous, diffData, outData, 1, 4);
  EXPECT_EQ(outData[0], 3);
  EXPECT_EQ(outData[1], 9);
  EXPECT_EQ(outData[2], 12);
  EXPECT_EQ(outData[3], 10);
}

TEST(NlcDecHelpersTest, DecodesForwardTimeDifferences) {
  const SCHAR diffData[4] = {3, -1, 2, 0};
  const SCHAR previous[4] = {10, 10, 10, 10};
  SCHAR outData[4] = {};

  diff_time_decode_forwards(previous, diffData, outData, 1, 4);
  EXPECT_EQ(outData[0], 3);
  EXPECT_EQ(outData[1], 11);
  EXPECT_EQ(outData[2], 8);
  EXPECT_EQ(outData[3], 10);
}

TEST(NlcDecHelpersTest, AttachesLeastSignificantBitsAndAppliesOffset) {
  BitstreamHarness harness;
  harness.Write(3, 2);
  harness.Write(0, 2);
  SCHAR msb[2] = {1, 2};
  SCHAR outData[2] = {};

  const ERROR_t err =
      attach_lsb(harness.ResetReader(), msb, 1, 2, 2, outData);

  EXPECT_EQ(err, HUFFDEC_OK);
  EXPECT_EQ(outData[0], 6);
  EXPECT_EQ(outData[1], 7);
}
