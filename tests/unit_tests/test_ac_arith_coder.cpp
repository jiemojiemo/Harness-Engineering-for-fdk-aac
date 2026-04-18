#include <algorithm>
#include <array>

#include <gtest/gtest.h>

#include "ac_arith_coder.h"

#undef H_ALLOC_MEM
#define H_ALLOC_MEM(name, type)         \
  static type *Get##name(int n = 0);    \
  static void Free##name(type **p);     \
  static UINT GetRequiredMem##name(void);
#undef C_ALLOC_MEM
#define C_ALLOC_MEM(name, type, num)                    \
  static type *Get##name(int n) {                       \
    FDK_ASSERT((n) == 0);                               \
    return ((type *)FDKcalloc(num, sizeof(type)));      \
  }                                                     \
  static void Free##name(type **p) {                    \
    if (p != NULL) {                                    \
      FDKfree(*p);                                      \
      *p = NULL;                                        \
    }                                                   \
  }                                                     \
  static UINT GetRequiredMem##name(void) {              \
    return ALGN_SIZE_EXTRES((num) * sizeof(type));      \
  }
#define CArco_Create CArco_Create_for_test
#define CArco_Destroy CArco_Destroy_for_test
#define CArco_DecodeArithData CArco_DecodeArithData_for_test
#include "../../libArithCoding/src/ac_arith_coder.cpp"
#undef CArco_DecodeArithData
#undef CArco_Destroy
#undef CArco_Create
#undef C_ALLOC_MEM
#undef H_ALLOC_MEM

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

TEST(ArithCoderHelpersTest, MultipliesAndScalesByStatisticBitDepth) {
  EXPECT_EQ(mul_sbc_14bits(1 << stat_bitsnew, 3), 3);
  EXPECT_EQ(mul_sbc_14bits(7, 1 << stat_bitsnew), 7);
  EXPECT_EQ(mul_sbc_14bits(9, 9), 0);
}

TEST(ArithCoderHelpersTest, CopyTableExpandsShortHistoryIntoRepeatedPairs) {
  std::array<UCHAR, 16> table = {};
  table[2] = 10;
  table[3] = 20;
  table[4] = 88;
  table[5] = 99;

  copyTableAmrwbArith2(table.data(), 2, 8);

  EXPECT_EQ(table[2], 10);
  EXPECT_EQ(table[3], 10);
  EXPECT_EQ(table[4], 10);
  EXPECT_EQ(table[5], 10);
  EXPECT_EQ(table[6], 20);
  EXPECT_EQ(table[7], 20);
  EXPECT_EQ(table[8], 20);
  EXPECT_EQ(table[9], 20);
  EXPECT_EQ(table[10], 88);
  EXPECT_EQ(table[11], 99);
}

TEST(ArithCoderHelpersTest, CopyTableDownsamplesHistoryWithSelectedStride) {
  std::array<UCHAR, 16> table = {};
  for (int i = 0; i < 8; ++i) {
    table[2 + i] = static_cast<UCHAR>((i + 1) * 10);
  }
  table[10] = 88;
  table[11] = 99;

  copyTableAmrwbArith2(table.data(), 8, 2);

  EXPECT_EQ(table[2], 10);
  EXPECT_EQ(table[3], 50);
  EXPECT_EQ(table[4], 88);
  EXPECT_EQ(table[5], 99);
}

TEST(ArithCoderHelpersTest, LookupProbabilityClassHandlesLowMiddleAndHighStates) {
  EXPECT_EQ(get_pk_v2(0), 1UL);
  EXPECT_EQ(get_pk_v2(1), 4UL);
  EXPECT_EQ(get_pk_v2(0x111), 0UL);
  EXPECT_EQ(get_pk_v2(0xFFFF), 24UL);
}

TEST(CArcoDecodeArithDataTest, RejectsAllZeroPositiveLengthPayload) {
  CArcoData* arco = CArco_Create();
  ASSERT_NE(arco, nullptr);
  std::array<UCHAR, 32> buffer = {};
  FDK_BITSTREAM reader = {};
  FDKinitBitStream(&reader, buffer.data(), buffer.size(), 64, BS_READER);
  std::array<FIXP_DBL, 8> spectrum = {};
  spectrum.fill((FIXP_DBL)123);

  const ARITH_CODING_ERROR error =
      CArco_DecodeArithData(arco, &reader, spectrum.data(), 2, 8, 1);

  EXPECT_EQ(error, ARITH_CODER_ERROR);
  EXPECT_EQ(arco->m_numberLinesPrev, 8);
  EXPECT_GE(FDKgetValidBits(&reader), 0);
  EXPECT_TRUE(std::all_of(spectrum.begin(), spectrum.end(),
                          [](FIXP_DBL value) { return value == (FIXP_DBL)0; }));
  CArco_Destroy(arco);
}

}  // namespace
