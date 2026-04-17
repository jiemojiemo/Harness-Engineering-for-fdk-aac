#include <array>

#include <gtest/gtest.h>

#define fdk_sacenc_ecDataPairEnc fdk_sacenc_ecDataPairEnc_for_test
#define fdk_sacenc_ecDataSingleEnc fdk_sacenc_ecDataSingleEnc_for_test
#include "../../libSACenc/src/sacenc_nlc_enc.cpp"
#undef fdk_sacenc_ecDataPairEnc
#undef fdk_sacenc_ecDataSingleEnc

namespace {

struct WriterReaderHarness {
  std::array<UCHAR, 32> buffer = {};
  FDK_BITSTREAM writer = {};
  FDK_BITSTREAM reader = {};

  WriterReaderHarness() {
    FDKinitBitStream(&writer, buffer.data(), buffer.size(), 0, BS_WRITER);
  }

  HANDLE_FDK_BITSTREAM ResetReader() {
    FDKinitBitStream(&reader, buffer.data(), buffer.size(), FDKgetValidBits(&writer),
                     BS_READER);
    return &reader;
  }
};

TEST(SacencNlcEncHelpersTest, SplitsLeastSignificantBitsAndMostSignificantBits) {
  const SHORT input[] = {-2, 3, 4};
  SHORT lsb[3] = {};
  SHORT msb[3] = {};

  split_lsb(input, 3, 3, lsb, msb);

  EXPECT_EQ(lsb[0], 1);
  EXPECT_EQ(lsb[1], 0);
  EXPECT_EQ(lsb[2], 1);
  EXPECT_EQ(msb[0], 0);
  EXPECT_EQ(msb[1], 3);
  EXPECT_EQ(msb[2], 3);
}

TEST(SacencNlcEncHelpersTest, AllowsSplittingWhenOneOutputBufferIsNull) {
  const SHORT input[] = {1, 2};
  SHORT lsb[2] = {};
  SHORT msb[2] = {};

  split_lsb(input, 1, 2, lsb, nullptr);
  split_lsb(input, 1, 2, nullptr, msb);

  EXPECT_EQ(lsb[0], 0);
  EXPECT_EQ(lsb[1], 1);
  EXPECT_EQ(msb[0], 1);
  EXPECT_EQ(msb[1], 1);
}

TEST(SacencNlcEncHelpersTest, WritesLsbValuesToBitstreamInOrder) {
  const SHORT lsb[] = {1, 0, 3};
  WriterReaderHarness harness;

  apply_lsb_coding(&harness.writer, lsb, 2, 3);

  HANDLE_FDK_BITSTREAM reader = harness.ResetReader();
  EXPECT_EQ(FDKreadBits(reader, 2), 1u);
  EXPECT_EQ(FDKreadBits(reader, 2), 0u);
  EXPECT_EQ(FDKreadBits(reader, 2), 3u);
}

TEST(SacencNlcEncHelpersTest, ComputesFrequencyDifferencesFromPreviousBand) {
  const SHORT input[] = {7, 10, 6, 6};
  SHORT output[4] = {};

  calc_diff_freq(input, output, 4);

  EXPECT_EQ(output[0], 7);
  EXPECT_EQ(output[1], 3);
  EXPECT_EQ(output[2], -4);
  EXPECT_EQ(output[3], 0);
}

TEST(SacencNlcEncHelpersTest, ComputesTimeDifferencesAgainstPreviousFrame) {
  const SHORT input[] = {5, 8, 10};
  const SHORT prev[] = {2, 6, 11};
  SHORT output[5] = {};

  calc_diff_time(input, prev, output, 3);

  EXPECT_EQ(output[0], 5);
  EXPECT_EQ(output[1], 2);
  EXPECT_EQ(output[2], 3);
  EXPECT_EQ(output[3], 2);
  EXPECT_EQ(output[4], -1);
}

TEST(SacencNlcEncHelpersTest, EncodesSymmetryBitsForOddAndNegativePairs) {
  SHORT pair[2] = {2, -5};
  SHORT symBits = 0;

  const INT numSbits = sym_check(pair, 7, &symBits);

  EXPECT_EQ(numSbits, 2);
  EXPECT_EQ(symBits, 3);
  EXPECT_EQ(pair[0], 6);
  EXPECT_EQ(pair[1], 4);
}

TEST(SacencNlcEncHelpersTest, EncodesSymmetryBitsForEvenPairsWithoutOutputBuffer) {
  SHORT pair[2] = {-3, -1};

  const INT numSbits = sym_check(pair, 9, nullptr);

  EXPECT_EQ(numSbits, 2);
  EXPECT_EQ(pair[0], 2);
  EXPECT_EQ(pair[1], 1);
}

TEST(SacencNlcEncHelpersTest, ComputesIntegerLogarithmForZeroPowersAndInBetweenValues) {
  EXPECT_EQ(ilog2(0), 0);
  EXPECT_EQ(ilog2(1), 0);
  EXPECT_EQ(ilog2(2), 1);
  EXPECT_EQ(ilog2(8), 3);
  EXPECT_EQ(ilog2(9), 4);
}

TEST(SacencNlcEncHelpersTest, CalculatesPcmBitCountsForKnownChunkLayouts) {
  EXPECT_EQ(calc_pcm_bits(7, 3), 12);
  EXPECT_EQ(calc_pcm_bits(5, 7), 15);
  EXPECT_EQ(calc_pcm_bits(5, 13), 19);
  EXPECT_EQ(calc_pcm_bits(4, 4), 8);
}

TEST(SacencNlcEncHelpersTest, AppliesPcmCodingForSingleVectorGroups) {
  const SHORT values[] = {0, 1, 2, 0, 1, 2};
  WriterReaderHarness harness;

  apply_pcm_coding(&harness.writer, values, nullptr, 0, 6, 5);

  HANDLE_FDK_BITSTREAM reader = harness.ResetReader();
  EXPECT_EQ(FDKreadBits(reader, 7), 7u);
  EXPECT_EQ(FDKreadBits(reader, 7), 7u);
}

TEST(SacencNlcEncHelpersTest, AppliesPcmCodingForInterleavedDualVectors) {
  const SHORT values1[] = {0, 2};
  const SHORT values2[] = {1, 3};
  WriterReaderHarness harness;

  apply_pcm_coding(&harness.writer, values1, values2, 1, 4, 3);

  HANDLE_FDK_BITSTREAM reader = harness.ResetReader();
  EXPECT_EQ(FDKreadBits(reader, 7), 58u);
}

TEST(SacencNlcEncHelpersTest, SelectsLavStepAndDiffOffsetsPerDataType) {
  EXPECT_EQ(get_next_lav_step(4, t_CLD), 1);
  EXPECT_EQ(get_next_lav_step(8, t_CLD), 3);
  EXPECT_EQ(get_next_lav_step(10, t_CLD), -1);

  EXPECT_EQ(get_next_lav_step(2, t_ICC), 1);
  EXPECT_EQ(get_next_lav_step(7, t_ICC), 3);
  EXPECT_EQ(get_next_lav_step(8, t_ICC), -1);

  EXPECT_EQ(diff_type_offset(DIFF_FREQ), 0);
  EXPECT_EQ(diff_type_offset(DIFF_TIME), 2);
}

}  // namespace
