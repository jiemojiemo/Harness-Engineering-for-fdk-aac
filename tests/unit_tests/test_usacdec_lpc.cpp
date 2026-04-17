#include <algorithm>
#include <array>
#include <initializer_list>
#include <utility>

#include <gtest/gtest.h>

#include "FDK_trigFcts.h"
#include "usacdec_lpc.h"

namespace {

template <size_t N>
FDK_BITSTREAM MakeReader(
    std::array<UCHAR, N> *buffer,
    std::initializer_list<std::pair<UINT, UINT>> bitFields) {
  FDK_BITSTREAM writer;
  FDKinitBitStream(&writer, buffer->data(), buffer->size(), 0, BS_WRITER);
  for (const auto &field : bitFields) {
    FDKwriteBits(&writer, field.first, field.second);
  }

  FDK_BITSTREAM reader;
  FDKinitBitStream(&reader, buffer->data(), buffer->size(),
                   FDKgetValidBits(&writer), BS_READER);
  return reader;
}

FDK_BITSTREAM MakeInvalidAvqReader(std::array<UCHAR, 64> *buffer) {
  FDK_BITSTREAM writer;
  FDKinitBitStream(&writer, buffer->data(), buffer->size(), 0, BS_WRITER);
  FDKwriteBits(&writer, 3, 2);
  for (int i = 0; i < 37; ++i) {
    FDKwriteBits(&writer, 1, 1);
  }
  FDKwriteBits(&writer, 0, 1);
  FDKwriteBits(&writer, 0, 12);
  for (int i = 0; i < 8; ++i) {
    FDKwriteBits(&writer, 0, 19);
  }

  FDK_BITSTREAM reader;
  FDKinitBitStream(&reader, buffer->data(), buffer->size(),
                   FDKgetValidBits(&writer), BS_READER);
  return reader;
}

FIXP_LPC LsfToLsp(FIXP_LPC lsf) {
  return FX_DBL2FX_LPC(fixp_cos(
      fMult(lsf, FL2FXCONST_SGL((1 << LSPARG_SCALE) * M_PI / 6400.0)),
      LSF_SCALE - LSPARG_SCALE));
}

}  // namespace

TEST(CLpcDecodeAVQTest, ClearsOutputForZeroCodebookMode) {
  std::array<UCHAR, 4> buffer = {};
  FDK_BITSTREAM bitstream = MakeReader(&buffer, {{0, 1}});
  std::array<FIXP_DBL, 8> output = {};
  output.fill((FIXP_DBL)123);

  const int result = CLpc_DecodeAVQ(&bitstream, output.data(), 1, 1, 8);

  EXPECT_EQ(result, 0);
  EXPECT_TRUE(std::all_of(output.begin(), output.end(),
                          [](FIXP_DBL value) { return value == 0; }));
}

TEST(CLpcDecodeAVQTest, DecodesBaseCodebookIndex) {
  std::array<UCHAR, 4> buffer = {};
  FDK_BITSTREAM bitstream = MakeReader(&buffer, {{0, 2}, {0, 8}});
  std::array<FIXP_DBL, 8> output = {};
  output.fill((FIXP_DBL)-1);

  const int result = CLpc_DecodeAVQ(&bitstream, output.data(), 0, 1, 8);

  EXPECT_EQ(result, 0);
  EXPECT_TRUE(std::any_of(output.begin(), output.end(),
                          [](FIXP_DBL value) { return value != -1; }));
}

TEST(CLpcDecodeAVQTest, RejectsCodebookNumberAboveSupportedRange) {
  std::array<UCHAR, 64> buffer = {};
  FDK_BITSTREAM bitstream = MakeInvalidAvqReader(&buffer);
  std::array<FIXP_DBL, 8> output = {};

  EXPECT_EQ(CLpc_DecodeAVQ(&bitstream, output.data(), 0, 1, 8), -1);
}

TEST(CLpcConcealTest, ResetsInitialFrameFromDefaultLsf) {
  FIXP_LPC lsp[5][M_LP_FILTER_ORDER] = {};
  FIXP_LPC lpc4Lsf[M_LP_FILTER_ORDER] = {};
  FIXP_LPC adaptiveMean[M_LP_FILTER_ORDER] = {};
  for (int i = 0; i < M_LP_FILTER_ORDER; ++i) {
    adaptiveMean[i] = fdk_dec_lsf_init[i];
  }

  CLpc_Conceal(lsp, lpc4Lsf, adaptiveMean, 1);

  EXPECT_EQ(lsp[0][0], LsfToLsp(fdk_dec_lsf_init[0]));
  EXPECT_EQ(lsp[0][M_LP_FILTER_ORDER - 1],
            LsfToLsp(fdk_dec_lsf_init[M_LP_FILTER_ORDER - 1]));
  EXPECT_NE(lpc4Lsf[0], (FIXP_LPC)0);
  EXPECT_NE(lpc4Lsf[M_LP_FILTER_ORDER - 1], (FIXP_LPC)0);
}

TEST(CLpcConcealTest, CarriesPreviousLpcFourWhenFrameIsNotInitial) {
  FIXP_LPC lsp[5][M_LP_FILTER_ORDER] = {};
  FIXP_LPC lpc4Lsf[M_LP_FILTER_ORDER] = {};
  FIXP_LPC adaptiveMean[M_LP_FILTER_ORDER] = {};
  for (int i = 0; i < M_LP_FILTER_ORDER; ++i) {
    lpc4Lsf[i] = fdk_dec_lsf_init[i] + (FIXP_LPC)(i + 1);
    adaptiveMean[i] = fdk_dec_lsf_init[i];
  }
  const FIXP_LPC previousFirst = lpc4Lsf[0];

  CLpc_Conceal(lsp, lpc4Lsf, adaptiveMean, 0);

  EXPECT_EQ(lsp[0][0], LsfToLsp(previousFirst));
  EXPECT_NE(lpc4Lsf[0], previousFirst);
}

TEST(ELpcAWeightTest, AppliesProgressiveWeightingFactor) {
  std::array<FIXP_LPC, 4> input = {
      FL2FXCONST_LPC(0.5f), FL2FXCONST_LPC(-0.25f),
      FL2FXCONST_LPC(0.125f), FL2FXCONST_LPC(-0.0625f)};
  std::array<FIXP_LPC, 4> weighted = {};
  FIXP_DBL factor = FL2FXCONST_DBL(0.92f);

  E_LPC_a_weight(weighted.data(), input.data(), input.size());

  for (size_t i = 0; i < input.size(); ++i) {
    EXPECT_EQ(weighted[i], FX_DBL2FX_LPC(fMult(input[i], factor)));
    factor = fMult(factor, FL2FXCONST_DBL(0.92f));
  }
}

TEST(CLpdDecodeGainTest, HigherGainCodeProducesLargerDecodedGain) {
  FIXP_DBL lowGain = 0;
  FIXP_DBL highGain = 0;
  INT lowExponent = 0;
  INT highExponent = 0;

  CLpd_DecodeGain(&lowGain, &lowExponent, 0);
  CLpd_DecodeGain(&highGain, &highExponent, 28);

  EXPECT_GT(lowGain, (FIXP_DBL)0);
  EXPECT_TRUE(highExponent > lowExponent ||
              (highExponent == lowExponent && highGain > lowGain));
}

TEST(ELpcLspConversionTest, ProducesLpCoefficientsFromConcealedLsp) {
  FIXP_LPC lsp[5][M_LP_FILTER_ORDER] = {};
  FIXP_LPC lpc4Lsf[M_LP_FILTER_ORDER] = {};
  FIXP_LPC adaptiveMean[M_LP_FILTER_ORDER] = {};
  std::array<FIXP_LPC, M_LP_FILTER_ORDER> a = {};
  INT aExp = 0;
  for (int i = 0; i < M_LP_FILTER_ORDER; ++i) {
    adaptiveMean[i] = fdk_dec_lsf_init[i];
  }
  CLpc_Conceal(lsp, lpc4Lsf, adaptiveMean, 1);

  E_LPC_f_lsp_a_conversion(lsp[0], a.data(), &aExp);

  EXPECT_NE(a[0], (FIXP_LPC)0);
  EXPECT_NE(a[M_LP_FILTER_ORDER - 1], (FIXP_LPC)0);
  EXPECT_GT(aExp, -32);
  EXPECT_LT(aExp, 32);
}
