#include <algorithm>
#include <array>

#include <gtest/gtest.h>

#include "ac_arith_coder.h"

namespace {

struct BitstreamHarness {
  std::array<UCHAR, 32> buffer = {};
  FDK_BITSTREAM reader = {};

  BitstreamHarness() {
    FDKinitBitStream(&reader, buffer.data(), buffer.size(), 0, BS_READER);
  }
};

TEST(CArcoDecodeArithDataTest, RejectsWhenMaximumLengthIsSmallerThanDecodedLength) {
  CArcoData* arco = CArco_Create();
  ASSERT_NE(arco, nullptr);
  BitstreamHarness harness;
  std::array<FIXP_DBL, 8> spectrum = {};
  spectrum.fill((FIXP_DBL)123);

  const ARITH_CODING_ERROR error =
      CArco_DecodeArithData(arco, &harness.reader, spectrum.data(), 8, 6, 1);

  EXPECT_EQ(error, ARITH_CODER_ERROR);
  EXPECT_TRUE(std::all_of(spectrum.begin(), spectrum.end(),
                          [](FIXP_DBL value) { return value == (FIXP_DBL)123; }));
  CArco_Destroy(arco);
}

TEST(CArcoDecodeArithDataTest, ResetsContextAndSeedsPreviousTableWhenNoCoefficientsAreDecoded) {
  CArcoData* arco = CArco_Create();
  ASSERT_NE(arco, nullptr);
  BitstreamHarness harness;
  std::array<FIXP_DBL, 8> spectrum = {};
  spectrum.fill((FIXP_DBL)456);
  arco->m_numberLinesPrev = 2;
  std::fill(std::begin(arco->c_prev), std::end(arco->c_prev), (UCHAR)9);

  const ARITH_CODING_ERROR error =
      CArco_DecodeArithData(arco, &harness.reader, spectrum.data(), 0, 8, 1);

  EXPECT_EQ(error, ARITH_CODER_OK);
  EXPECT_EQ(arco->m_numberLinesPrev, 8);
  EXPECT_TRUE(std::all_of(spectrum.begin(), spectrum.end(),
                          [](FIXP_DBL value) { return value == (FIXP_DBL)0; }));
  EXPECT_EQ(arco->c_prev[0], 0);
  EXPECT_EQ(arco->c_prev[1], 0);
  for (int i = 2; i < 2 + (8 >> 1); ++i) {
    EXPECT_EQ(arco->c_prev[i], 1) << "index=" << i;
  }
  CArco_Destroy(arco);
}

TEST(CArcoDecodeArithDataTest, RejectsLengthChangeWithoutPreviousContext) {
  CArcoData* arco = CArco_Create();
  ASSERT_NE(arco, nullptr);
  BitstreamHarness harness;
  std::array<FIXP_DBL, 8> spectrum = {};
  spectrum.fill((FIXP_DBL)789);
  arco->m_numberLinesPrev = 0;

  const ARITH_CODING_ERROR error =
      CArco_DecodeArithData(arco, &harness.reader, spectrum.data(), 4, 8, 0);

  EXPECT_EQ(error, ARITH_CODER_ERROR);
  EXPECT_TRUE(std::all_of(spectrum.begin(), spectrum.end(),
                          [](FIXP_DBL value) { return value == (FIXP_DBL)0; }));
  EXPECT_EQ(arco->m_numberLinesPrev, 0);
  CArco_Destroy(arco);
}

TEST(CArcoDecodeArithDataTest, AcceptsLengthTransitionWhenPreviousContextExists) {
  CArcoData* arco = CArco_Create();
  ASSERT_NE(arco, nullptr);
  BitstreamHarness harness;
  std::array<FIXP_DBL, 16> spectrum = {};

  arco->m_numberLinesPrev = 8;
  arco->c_prev[2] = 3;
  arco->c_prev[3] = 5;
  arco->c_prev[4] = 7;
  arco->c_prev[5] = 9;
  arco->c_prev[6] = 11;
  arco->c_prev[7] = 13;

  const ARITH_CODING_ERROR error =
      CArco_DecodeArithData(arco, &harness.reader, spectrum.data(), 0, 16, 0);

  EXPECT_EQ(error, ARITH_CODER_OK);
  EXPECT_EQ(arco->m_numberLinesPrev, 16);
  for (int i = 2; i < 2 + (16 >> 1); ++i) {
    EXPECT_EQ(arco->c_prev[i], 1) << "index=" << i;
  }
  CArco_Destroy(arco);
}

}  // namespace
