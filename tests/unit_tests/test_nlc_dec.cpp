#include <array>

#include <gtest/gtest.h>

#include "nlc_dec.h"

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
