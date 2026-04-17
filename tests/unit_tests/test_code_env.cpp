#include <array>

#include <gtest/gtest.h>

#include "../../libSBRenc/src/code_env.h"
#include "../../libSBRenc/src/code_env_internal.h"
#include "../../libSBRenc/src/sbrenc_rom.h"

TEST(FDKsbrEncInitSbrHuffmanTablesTest, RejectsNullHandlesAndInvalidAmpRes) {
  SBR_ENV_DATA envData{};
  SBR_CODE_ENVELOPE envCode{};
  SBR_CODE_ENVELOPE noiseCode{};

  EXPECT_EQ(FDKsbrEnc_InitSbrHuffmanTables(nullptr, &envCode, &noiseCode,
                                           SBR_AMP_RES_3_0),
            1);
  EXPECT_EQ(FDKsbrEnc_InitSbrHuffmanTables(&envData, nullptr, &noiseCode,
                                           SBR_AMP_RES_3_0),
            1);
  EXPECT_EQ(FDKsbrEnc_InitSbrHuffmanTables(&envData, &envCode, &noiseCode,
                                           static_cast<AMP_RES>(7)),
            1);
}

TEST(FDKsbrEncInitSbrHuffmanTablesTest, ConfiguresTablesForThreeDbAmplitudeMode) {
  SBR_ENV_DATA envData{};
  SBR_CODE_ENVELOPE envCode{};
  SBR_CODE_ENVELOPE noiseCode{};

  ASSERT_EQ(FDKsbrEnc_InitSbrHuffmanTables(&envData, &envCode, &noiseCode,
                                           SBR_AMP_RES_3_0),
            0);
  EXPECT_EQ(envData.init_sbr_amp_res, SBR_AMP_RES_3_0);
  EXPECT_EQ(envData.codeBookScfLav, CODE_BOOK_SCF_LAV11);
  EXPECT_EQ(envCode.start_bits, SI_SBR_START_ENV_BITS_AMP_RES_3_0);
  EXPECT_EQ(envCode.start_bits_balance, SI_SBR_START_ENV_BITS_BALANCE_AMP_RES_3_0);
  EXPECT_EQ(envCode.hufftableTimeL, v_Huff_envelopeLevelL11T);
  EXPECT_EQ(noiseCode.hufftableTimeL, v_Huff_NoiseLevelL11T);
}

TEST(FDKsbrEncInitSbrHuffmanTablesTest, ConfiguresTablesForOnePointFiveDbAmplitudeMode) {
  SBR_ENV_DATA envData{};
  SBR_CODE_ENVELOPE envCode{};
  SBR_CODE_ENVELOPE noiseCode{};

  ASSERT_EQ(FDKsbrEnc_InitSbrHuffmanTables(&envData, &envCode, &noiseCode,
                                           SBR_AMP_RES_1_5),
            0);
  EXPECT_EQ(envData.init_sbr_amp_res, SBR_AMP_RES_1_5);
  EXPECT_EQ(envData.codeBookScfLav, CODE_BOOK_SCF_LAV10);
  EXPECT_EQ(envCode.start_bits, SI_SBR_START_ENV_BITS_AMP_RES_1_5);
  EXPECT_EQ(envCode.start_bits_balance, SI_SBR_START_ENV_BITS_BALANCE_AMP_RES_1_5);
  EXPECT_EQ(envCode.hufftableFreqL, v_Huff_envelopeLevelL10F);
}

TEST(CodeEnvHelpersTest, MapsLowResolutionBandsForPositiveNegativeAndHighOffsets) {
  EXPECT_EQ(indexLow2High(1, 0, FREQ_RES_LOW), 0);
  EXPECT_EQ(indexLow2High(1, 2, FREQ_RES_LOW), 3);
  EXPECT_EQ(indexLow2High(-1, 0, FREQ_RES_LOW), 0);
  EXPECT_EQ(indexLow2High(-1, 2, FREQ_RES_LOW), 5);
  EXPECT_EQ(indexLow2High(4, 2, FREQ_RES_HIGH), 2);

  std::array<SCHAR, MAX_FREQ_COEFFS> prevData{};
  mapLowResEnergyVal(7, prevData.data(), 1, 0, FREQ_RES_LOW);
  mapLowResEnergyVal(9, prevData.data(), 1, 2, FREQ_RES_LOW);
  mapLowResEnergyVal(11, prevData.data(), -1, 0, FREQ_RES_LOW);
  mapLowResEnergyVal(13, prevData.data(), 0, 4, FREQ_RES_HIGH);

  EXPECT_EQ(prevData[0], 11);
  EXPECT_EQ(prevData[1], 11);
  EXPECT_EQ(prevData[2], 11);
  EXPECT_EQ(prevData[3], 9);
  EXPECT_EQ(prevData[4], 13);
  EXPECT_EQ(prevData[5], 0);
}

TEST(CodeEnvHelpersTest, ClampsOutOfRangeLevelDeltasAndReturnsEscapeBits) {
  std::array<UCHAR, 11> levelTable = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10};

  SCHAR unclampedDelta = 7;
  EXPECT_EQ(computeBits(&unclampedDelta, 5, 4, levelTable.data(),
                        nullptr, 0, 0),
            10000);
  EXPECT_EQ(unclampedDelta, 5);
}

TEST(CodeEnvHelpersTest, UsesBalanceTableForCoupledRightChannel) {
  std::array<UCHAR, 11> levelTable = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
  std::array<UCHAR, 9> balanceTable = {10, 11, 12, 13, 14, 15, 16, 17, 18};
  SCHAR balanceDelta = -3;
  EXPECT_EQ(computeBits(&balanceDelta, 5, 4, levelTable.data(), balanceTable.data(),
                        1, 1),
            11);
  EXPECT_EQ(balanceDelta, -3);
}

TEST(CodeEnvHelpersTest, UsesLevelTableForCoupledLeftChannel) {
  std::array<UCHAR, 11> levelTable = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
  std::array<UCHAR, 9> balanceTable = {10, 11, 12, 13, 14, 15, 16, 17, 18};
  SCHAR levelDelta = 2;
  EXPECT_EQ(computeBits(&levelDelta, 5, 4, levelTable.data(), balanceTable.data(),
                        1, 0),
            7);
}

TEST(FDKsbrEncCodeEnvelopeTest, ChoosesFrequencyCodingForHeaderEnvelope) {
  SBR_ENV_DATA envData{};
  SBR_CODE_ENVELOPE envCode{};
  SBR_CODE_ENVELOPE noiseCode{};
  std::array<INT, 2> nSfb = {2, 3};
  std::array<FREQ_RES, 1> freqRes = {FREQ_RES_LOW};
  std::array<INT, 1> directionVec = {-1};
  std::array<SCHAR, 2> sfbNrg = {10, 80};

  ASSERT_EQ(FDKsbrEnc_InitSbrCodeEnvelope(&envCode, nSfb.data(), 1, 0, 0), 0);
  ASSERT_EQ(FDKsbrEnc_InitSbrHuffmanTables(&envData, &envCode, &noiseCode,
                                           SBR_AMP_RES_3_0),
            0);

  FDKsbrEnc_codeEnvelope(sfbNrg.data(), freqRes.data(), &envCode,
                         directionVec.data(), 0, 1, 0, 1);

  EXPECT_EQ(directionVec[0], FREQ);
  EXPECT_EQ(sfbNrg[0], 10);
  EXPECT_LE(sfbNrg[1], envCode.codeBookScfLavFreq);
  EXPECT_EQ(envCode.sfb_nrg_prev[0], 10);
  EXPECT_EQ(envCode.sfb_nrg_prev[1], 80);
  EXPECT_EQ(envCode.sfb_nrg_prev[2], envCode.sfb_nrg_prev[1]);
}

TEST(FDKsbrEncCodeEnvelopeTest, ChoosesTimeCodingForCoupledBalanceChannel) {
  SBR_ENV_DATA envData{};
  SBR_CODE_ENVELOPE envCode{};
  SBR_CODE_ENVELOPE noiseCode{};
  std::array<INT, 2> nSfb = {2, 3};
  std::array<FREQ_RES, 1> freqRes = {FREQ_RES_LOW};
  std::array<INT, 1> directionVec = {-1};
  std::array<SCHAR, 2> sfbNrg = {4, 6};

  ASSERT_EQ(FDKsbrEnc_InitSbrCodeEnvelope(&envCode, nSfb.data(), 1, 0, 0), 0);
  ASSERT_EQ(FDKsbrEnc_InitSbrHuffmanTables(&envData, &envCode, &noiseCode,
                                           SBR_AMP_RES_1_5),
            0);

  envCode.upDate = 1;
  envCode.sfb_nrg_prev[0] = 4;
  envCode.sfb_nrg_prev[1] = 6;
  envCode.sfb_nrg_prev[2] = 6;

  FDKsbrEnc_codeEnvelope(sfbNrg.data(), freqRes.data(), &envCode,
                         directionVec.data(), 1, 1, 1, 0);

  EXPECT_EQ(directionVec[0], TIME);
  EXPECT_EQ(sfbNrg[0], 0);
  EXPECT_EQ(sfbNrg[1], 0);
  EXPECT_EQ(envCode.upDate, 1);
}
