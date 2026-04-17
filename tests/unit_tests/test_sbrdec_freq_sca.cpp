#include <gtest/gtest.h>
#include "libSBRdec/src/sbrdec_freq_sca.h"
#include "libSBRdec/src/env_extr.h"
#include "libFDK/include/common_fix.h"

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
  }
};

TEST_F(SbrFreqScaTest, UpdateFreqScale_LinearMode_AlterScale0) {
  headerData.bs_data.freqScale = 0;
  headerData.bs_data.alterScale = 0;
  headerData.bs_data.startFreq = 5;
  headerData.bs_data.stopFreq = 10;
  headerData.sbrProcSmplRate = 48000;

  SBR_ERROR err = sbrdecUpdateFreqScale(v_k_master, &numMaster, 48000, &headerData, 0);

  EXPECT_EQ(err, SBRDEC_OK);
  EXPECT_EQ(numMaster, 19);
  EXPECT_EQ(v_k_master[0], 10);
  EXPECT_EQ(v_k_master[numMaster], 48);
  ExpectStrictlyIncreasingMasterBands();
}

TEST_F(SbrFreqScaTest, UpdateFreqScale_LinearMode_AlterScale1) {
  headerData.bs_data.freqScale = 0;
  headerData.bs_data.alterScale = 1;
  headerData.bs_data.startFreq = 5;
  headerData.bs_data.stopFreq = 10;
  headerData.sbrProcSmplRate = 48000;

  SBR_ERROR err = sbrdecUpdateFreqScale(v_k_master, &numMaster, 48000, &headerData, 0);

  EXPECT_EQ(err, SBRDEC_OK);
  EXPECT_EQ(numMaster, 20);
  EXPECT_EQ(v_k_master[0], 10);
  EXPECT_EQ(v_k_master[numMaster], 48);
  ExpectStrictlyIncreasingMasterBands();
}

TEST_F(SbrFreqScaTest, UpdateFreqScale_BarkMode_FreqScale1) {
  headerData.bs_data.freqScale = 1;
  headerData.bs_data.alterScale = 0;
  headerData.bs_data.startFreq = 5;
  headerData.bs_data.stopFreq = 10;
  headerData.sbrProcSmplRate = 48000;

  SBR_ERROR err = sbrdecUpdateFreqScale(v_k_master, &numMaster, 48000, &headerData, 0);

  EXPECT_EQ(err, SBRDEC_OK);
  EXPECT_EQ(numMaster, 9);
  EXPECT_EQ(v_k_master[0], 10);
  EXPECT_EQ(v_k_master[numMaster], 48);
  ExpectStrictlyIncreasingMasterBands();
}

TEST_F(SbrFreqScaTest, UpdateFreqScale_BarkMode_FreqScale2) {
  headerData.bs_data.freqScale = 2;
  headerData.bs_data.alterScale = 0;
  headerData.bs_data.startFreq = 5;
  headerData.bs_data.stopFreq = 10;
  headerData.sbrProcSmplRate = 48000;

  SBR_ERROR err = sbrdecUpdateFreqScale(v_k_master, &numMaster, 48000, &headerData, 0);

  EXPECT_EQ(err, SBRDEC_OK);
  EXPECT_EQ(numMaster, 12);
  EXPECT_EQ(v_k_master[0], 10);
  EXPECT_EQ(v_k_master[numMaster], 48);
  ExpectStrictlyIncreasingMasterBands();
}

TEST_F(SbrFreqScaTest, UpdateFreqScale_BarkMode_FreqScale3) {
  headerData.bs_data.freqScale = 3;
  headerData.bs_data.alterScale = 0;
  headerData.bs_data.startFreq = 5;
  headerData.bs_data.stopFreq = 10;
  headerData.sbrProcSmplRate = 48000;

  SBR_ERROR err = sbrdecUpdateFreqScale(v_k_master, &numMaster, 48000, &headerData, 0);

  EXPECT_EQ(err, SBRDEC_OK);
  EXPECT_EQ(numMaster, 13);
  EXPECT_EQ(v_k_master[0], 10);
  EXPECT_EQ(v_k_master[numMaster], 48);
  ExpectStrictlyIncreasingMasterBands();
}

TEST_F(SbrFreqScaTest, UpdateFreqScale_VariousSampleRates) {
  UINT sampleRates[] = {16000, 22050, 24000, 32000, 40000, 44100, 48000, 64000, 88200, 96000, 128000, 176400, 192000};

  for (UINT fs : sampleRates) {
    headerData.bs_data.freqScale = 1;
    headerData.bs_data.alterScale = 0;
    headerData.bs_data.startFreq = 5;
    headerData.bs_data.stopFreq = 10;
    headerData.sbrProcSmplRate = fs;

    SBR_ERROR err = sbrdecUpdateFreqScale(v_k_master, &numMaster, fs, &headerData, 0);

    EXPECT_EQ(err, SBRDEC_OK) << "Failed for sample rate: " << fs;
    EXPECT_GT(numMaster, 1) << "No master bands for sample rate: " << fs;
    EXPECT_LT(v_k_master[0], v_k_master[numMaster]) << "sample rate: " << fs;
  }
}

TEST_F(SbrFreqScaTest, UpdateFreqScale_StopFreq14) {
  headerData.bs_data.freqScale = 1;
  headerData.bs_data.alterScale = 0;
  headerData.bs_data.startFreq = 5;
  headerData.bs_data.stopFreq = 14;
  headerData.sbrProcSmplRate = 48000;

  SBR_ERROR err = sbrdecUpdateFreqScale(v_k_master, &numMaster, 48000, &headerData, 0);

  EXPECT_EQ(err, SBRDEC_OK);
  EXPECT_EQ(numMaster, 12);
  EXPECT_EQ(v_k_master[numMaster], 64);
  ExpectStrictlyIncreasingMasterBands();
}

TEST_F(SbrFreqScaTest, UpdateFreqScale_StopFreq15) {
  headerData.bs_data.freqScale = 1;
  headerData.bs_data.alterScale = 0;
  headerData.bs_data.startFreq = 5;
  headerData.bs_data.stopFreq = 15;
  headerData.sbrProcSmplRate = 48000;

  SBR_ERROR err = sbrdecUpdateFreqScale(v_k_master, &numMaster, 48000, &headerData, 0);

  EXPECT_EQ(err, SBRDEC_OK);
  EXPECT_EQ(numMaster, 15);
  EXPECT_EQ(v_k_master[numMaster], 64);
  ExpectStrictlyIncreasingMasterBands();
}

TEST_F(SbrFreqScaTest, UpdateFreqScale_QuadRate) {
  headerData.bs_data.freqScale = 1;
  headerData.bs_data.alterScale = 0;
  headerData.bs_data.startFreq = 5;
  headerData.bs_data.stopFreq = 10;
  headerData.sbrProcSmplRate = 96000;

  SBR_ERROR err = sbrdecUpdateFreqScale(v_k_master, &numMaster, 96000, &headerData, SBRDEC_QUAD_RATE);

  EXPECT_EQ(err, SBRDEC_OK);
  EXPECT_EQ(numMaster, 6);
  EXPECT_EQ(v_k_master[0], 5);
  EXPECT_EQ(v_k_master[numMaster], 24);
  ExpectStrictlyIncreasingMasterBands();
}

TEST_F(SbrFreqScaTest, UpdateFreqScale_USAC_Syntax) {
  headerData.bs_data.freqScale = 1;
  headerData.bs_data.alterScale = 0;
  headerData.bs_data.startFreq = 5;
  headerData.bs_data.stopFreq = 10;
  headerData.sbrProcSmplRate = 48000;

  SBR_ERROR err = sbrdecUpdateFreqScale(v_k_master, &numMaster, 48000, &headerData, SBRDEC_SYNTAX_USAC);

  EXPECT_EQ(err, SBRDEC_OK);
  EXPECT_EQ(numMaster, 9);
  EXPECT_EQ(v_k_master[0], 10);
  EXPECT_EQ(v_k_master[numMaster], 48);
  ExpectStrictlyIncreasingMasterBands();
}

TEST_F(SbrFreqScaTest, ResetFreqBandTables_Basic) {
  headerData.bs_data.freqScale = 1;
  headerData.bs_data.alterScale = 0;
  headerData.bs_data.startFreq = 5;
  headerData.bs_data.stopFreq = 10;
  headerData.bs_data.noise_bands = 2;
  headerData.sbrProcSmplRate = 48000;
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
  headerData.sbrProcSmplRate = 48000;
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
