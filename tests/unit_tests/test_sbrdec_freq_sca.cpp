#include <gtest/gtest.h>
#include "sbrdec_freq_sca.h"
#include "env_extr.h"
#include "common_fix.h"

class SbrFreqScaTest : public ::testing::Test {
protected:
  SBR_HEADER_DATA headerData;
  UCHAR v_k_master[MAX_FREQ_COEFFS + 1];
  UCHAR numMaster;

  void ExpectStrictlyIncreasingMasterBands() {
    ASSERT_GT(numMaster, 1);
    for (int i = 1; i <= numMaster; ++i) {
      EXPECT_LT(v_k_master[i - 1], v_k_master[i]) << "index=" << i;
    }
  }

  void SetUp() override {
    FDKmemclear(&headerData, sizeof(headerData));
    FDKmemclear(v_k_master, sizeof(v_k_master));
    numMaster = 0;
    headerData.numberOfAnalysisBands = 32;
    headerData.freqBandData.freqBandTable[0] =
        headerData.freqBandData.freqBandTableLo;
    headerData.freqBandData.freqBandTable[1] =
        headerData.freqBandData.freqBandTableHi;
  }
};

TEST_F(SbrFreqScaTest, UpdateFreqScale_LinearMode_AlterScale0) {
  headerData.bs_data.freqScale = 0;
  headerData.bs_data.alterScale = 0;
  headerData.bs_data.startFreq = 5;
  headerData.bs_data.stopFreq = 10;
  headerData.sbrProcSmplRate = 32000;

  SBR_ERROR err = sbrdecUpdateFreqScale(v_k_master, &numMaster, 32000, &headerData, 0);

  ASSERT_EQ(err, SBRDEC_OK);
  EXPECT_EQ(numMaster, 38);
  EXPECT_EQ(v_k_master[0], 17);
  EXPECT_EQ(v_k_master[numMaster], 55);
  ExpectStrictlyIncreasingMasterBands();
}

TEST_F(SbrFreqScaTest, UpdateFreqScale_LinearMode_AlterScale1) {
  headerData.bs_data.freqScale = 0;
  headerData.bs_data.alterScale = 1;
  headerData.bs_data.startFreq = 5;
  headerData.bs_data.stopFreq = 10;
  headerData.sbrProcSmplRate = 32000;

  SBR_ERROR err = sbrdecUpdateFreqScale(v_k_master, &numMaster, 32000, &headerData, 0);

  ASSERT_EQ(err, SBRDEC_OK);
  EXPECT_EQ(numMaster, 20);
  EXPECT_EQ(v_k_master[0], 17);
  EXPECT_EQ(v_k_master[numMaster], 55);
  ExpectStrictlyIncreasingMasterBands();
}

TEST_F(SbrFreqScaTest, UpdateFreqScale_BarkMode_FreqScale1) {
  headerData.bs_data.freqScale = 1;
  headerData.bs_data.alterScale = 0;
  headerData.bs_data.startFreq = 5;
  headerData.bs_data.stopFreq = 10;
  headerData.sbrProcSmplRate = 32000;

  SBR_ERROR err = sbrdecUpdateFreqScale(v_k_master, &numMaster, 32000, &headerData, 0);

  ASSERT_EQ(err, SBRDEC_OK);
  EXPECT_EQ(numMaster, 20);
  EXPECT_EQ(v_k_master[0], 17);
  EXPECT_EQ(v_k_master[numMaster], 55);
  ExpectStrictlyIncreasingMasterBands();
}

TEST_F(SbrFreqScaTest, UpdateFreqScale_BarkMode_FreqScale2) {
  headerData.bs_data.freqScale = 2;
  headerData.bs_data.alterScale = 0;
  headerData.bs_data.startFreq = 5;
  headerData.bs_data.stopFreq = 10;
  headerData.sbrProcSmplRate = 32000;

  SBR_ERROR err = sbrdecUpdateFreqScale(v_k_master, &numMaster, 32000, &headerData, 0);

  ASSERT_EQ(err, SBRDEC_OK);
  EXPECT_EQ(numMaster, 16);
  EXPECT_EQ(v_k_master[0], 17);
  EXPECT_EQ(v_k_master[numMaster], 55);
  ExpectStrictlyIncreasingMasterBands();
}

TEST_F(SbrFreqScaTest, UpdateFreqScale_BarkMode_FreqScale3) {
  headerData.bs_data.freqScale = 3;
  headerData.bs_data.alterScale = 0;
  headerData.bs_data.startFreq = 5;
  headerData.bs_data.stopFreq = 10;
  headerData.sbrProcSmplRate = 32000;

  SBR_ERROR err = sbrdecUpdateFreqScale(v_k_master, &numMaster, 32000, &headerData, 0);

  ASSERT_EQ(err, SBRDEC_OK);
  EXPECT_EQ(numMaster, 14);
  EXPECT_EQ(v_k_master[0], 17);
  EXPECT_EQ(v_k_master[numMaster], 55);
  ExpectStrictlyIncreasingMasterBands();
}

TEST_F(SbrFreqScaTest, UpdateFreqScale_VariousSampleRates) {
  struct TestCase {
    UINT fs;
    SBR_ERROR expectedErr;
    UCHAR numMaster;
    UCHAR firstBand;
    UCHAR lastBand;
  };
  // Golden values: with freqScale=1, alterScale=0, startFreq=5, stopFreq=10.
  // Higher sample rates (>=44100) return SBRDEC_UNSUPPORTED_CONFIG for these
  // parameters because the frequency range exceeds the valid SBR configuration.
  TestCase cases[] = {
      {16000, SBRDEC_OK, 18, 21, 58},
      {22050, SBRDEC_OK, 20, 17, 55},
      {24000, SBRDEC_OK, 20, 17, 55},
      {32000, SBRDEC_OK, 20, 17, 55},
      {40000, SBRDEC_OK, 20, 17, 52},
      {44100, SBRDEC_UNSUPPORTED_CONFIG, 0, 0, 0},
      {48000, SBRDEC_UNSUPPORTED_CONFIG, 0, 0, 0},
      {96000, SBRDEC_UNSUPPORTED_CONFIG, 0, 0, 0},
      {192000, SBRDEC_UNSUPPORTED_CONFIG, 0, 0, 0},
  };

  for (const auto& tc : cases) {
    headerData.bs_data.freqScale = 1;
    headerData.bs_data.alterScale = 0;
    headerData.bs_data.startFreq = 5;
    headerData.bs_data.stopFreq = 10;
    headerData.sbrProcSmplRate = tc.fs;

    SBR_ERROR err = sbrdecUpdateFreqScale(v_k_master, &numMaster, tc.fs, &headerData, 0);
    EXPECT_EQ(err, tc.expectedErr) << "sample rate: " << tc.fs;
    if (tc.expectedErr == SBRDEC_OK) {
      EXPECT_EQ(numMaster, tc.numMaster) << "sample rate: " << tc.fs;
      EXPECT_EQ(v_k_master[0], tc.firstBand) << "sample rate: " << tc.fs;
      EXPECT_EQ(v_k_master[numMaster], tc.lastBand) << "sample rate: " << tc.fs;
      ExpectStrictlyIncreasingMasterBands();
    }
  }
}

TEST_F(SbrFreqScaTest, UpdateFreqScale_StopFreq14) {
  headerData.bs_data.freqScale = 1;
  headerData.bs_data.alterScale = 0;
  headerData.bs_data.startFreq = 5;
  headerData.bs_data.stopFreq = 14;
  headerData.sbrProcSmplRate = 32000;

  SBR_ERROR err = sbrdecUpdateFreqScale(v_k_master, &numMaster, 32000, &headerData, 0);

  ASSERT_EQ(err, SBRDEC_OK) << "stopFreq=14 with 32kHz should work (k2=2*k0)";
  EXPECT_EQ(numMaster, 12);
  EXPECT_EQ(v_k_master[0], 17);
  EXPECT_EQ(v_k_master[numMaster], 34);
  ExpectStrictlyIncreasingMasterBands();
}

TEST_F(SbrFreqScaTest, UpdateFreqScale_StopFreq15) {
  headerData.bs_data.freqScale = 1;
  headerData.bs_data.alterScale = 0;
  headerData.bs_data.startFreq = 5;
  headerData.bs_data.stopFreq = 15;
  headerData.sbrProcSmplRate = 32000;

  SBR_ERROR err = sbrdecUpdateFreqScale(v_k_master, &numMaster, 32000, &headerData, 0);

  ASSERT_EQ(err, SBRDEC_OK) << "stopFreq=15 with 32kHz should work (k2=3*k0)";
  EXPECT_EQ(numMaster, 20);
  EXPECT_EQ(v_k_master[0], 17);
  EXPECT_EQ(v_k_master[numMaster], 51);
  ExpectStrictlyIncreasingMasterBands();
}

TEST_F(SbrFreqScaTest, UpdateFreqScale_QuadRate) {
  headerData.bs_data.freqScale = 1;
  headerData.bs_data.alterScale = 0;
  headerData.bs_data.startFreq = 5;
  headerData.bs_data.stopFreq = 10;
  headerData.sbrProcSmplRate = 64000;

  SBR_ERROR err = sbrdecUpdateFreqScale(v_k_master, &numMaster, 64000, &headerData, SBRDEC_QUAD_RATE);

  ASSERT_EQ(err, SBRDEC_OK);
  EXPECT_EQ(numMaster, 18);
  EXPECT_EQ(v_k_master[0], 17);
  EXPECT_EQ(v_k_master[numMaster], 46);
  ExpectStrictlyIncreasingMasterBands();
}

TEST_F(SbrFreqScaTest, UpdateFreqScale_USAC_Syntax) {
  headerData.bs_data.freqScale = 1;
  headerData.bs_data.alterScale = 0;
  headerData.bs_data.startFreq = 5;
  headerData.bs_data.stopFreq = 10;
  headerData.sbrProcSmplRate = 32000;

  SBR_ERROR err = sbrdecUpdateFreqScale(v_k_master, &numMaster, 32000, &headerData, SBRDEC_SYNTAX_USAC);

  ASSERT_EQ(err, SBRDEC_OK);
  EXPECT_EQ(numMaster, 20);
  EXPECT_EQ(v_k_master[0], 17);
  EXPECT_EQ(v_k_master[numMaster], 55);
  ExpectStrictlyIncreasingMasterBands();
}

TEST_F(SbrFreqScaTest, ResetFreqBandTables_Basic) {
  headerData.bs_data.freqScale = 1;
  headerData.bs_data.alterScale = 0;
  headerData.bs_data.startFreq = 5;
  headerData.bs_data.stopFreq = 10;
  headerData.bs_data.noise_bands = 2;
  headerData.sbrProcSmplRate = 32000;
  headerData.bs_info.xover_band = 0;
  headerData.numberOfAnalysisBands = 32;

  SBR_ERROR err = resetFreqBandTables(&headerData, 0);

  EXPECT_EQ(err, SBRDEC_OK);
  EXPECT_GT(headerData.freqBandData.nSfb[0], 0);
  EXPECT_GT(headerData.freqBandData.nSfb[1], 0);
  EXPECT_GT(headerData.freqBandData.nNfb, 0);
}

TEST_F(SbrFreqScaTest, ResetFreqBandTables_NoiseBands0) {
  headerData.bs_data.freqScale = 1;
  headerData.bs_data.alterScale = 0;
  headerData.bs_data.startFreq = 5;
  headerData.bs_data.stopFreq = 10;
  headerData.bs_data.noise_bands = 0;
  headerData.sbrProcSmplRate = 32000;
  headerData.bs_info.xover_band = 0;
  headerData.numberOfAnalysisBands = 32;

  SBR_ERROR err = resetFreqBandTables(&headerData, 0);

  EXPECT_EQ(err, SBRDEC_OK);
  EXPECT_EQ(headerData.freqBandData.nNfb, 1);
}

TEST_F(SbrFreqScaTest, Shellsort_Basic) {
  UCHAR arr[] = {5, 2, 8, 1, 9};
  shellsort(arr, 5);

  EXPECT_EQ(arr[0], 1);
  EXPECT_EQ(arr[1], 2);
  EXPECT_EQ(arr[2], 5);
  EXPECT_EQ(arr[3], 8);
  EXPECT_EQ(arr[4], 9);
}

TEST_F(SbrFreqScaTest, DownSampleLoRes_Basic) {
  UCHAR freqBandTableRef[] = {10, 15, 20, 25, 30, 35, 40};
  UCHAR v_result[10];

  sbrdecDownSampleLoRes(v_result, 3, freqBandTableRef, 6);

  EXPECT_EQ(v_result[0], 10);
  EXPECT_EQ(v_result[3], 40);
}
