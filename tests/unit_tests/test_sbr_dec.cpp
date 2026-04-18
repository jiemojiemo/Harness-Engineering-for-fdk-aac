#include <array>

#include <gtest/gtest.h>

#define sbr_dec sbr_dec_for_test
#define createSbrDec createSbrDec_for_test
#define deleteSbrDec deleteSbrDec_for_test
#define resetSbrDec resetSbrDec_for_test
#include "../../libSBRdec/src/sbr_dec.cpp"
#undef sbr_dec
#undef createSbrDec
#undef deleteSbrDec
#undef resetSbrDec

namespace {

struct QmfGrid {
  std::array<std::array<FIXP_DBL, 64>, 10> real = {};
  std::array<std::array<FIXP_DBL, 64>, 10> imag = {};
  std::array<FIXP_DBL *, 10> realPtrs = {};
  std::array<FIXP_DBL *, 10> imagPtrs = {};

  QmfGrid() {
    for (size_t row = 0; row < real.size(); ++row) {
      realPtrs[row] = real[row].data();
      imagPtrs[row] = imag[row].data();
      for (size_t band = 0; band < real[row].size(); ++band) {
        real[row][band] = (FIXP_DBL)((row + 1) * 1000 + band);
        imag[row][band] = (FIXP_DBL)(-((row + 1) * 1000 + band));
      }
    }
  }
};

SBR_HEADER_DATA MakeSbrDecHeader(int numberTimeSlots = 16,
                                 int timeStep = 4) {
  SBR_HEADER_DATA header = {};
  header.numberTimeSlots = numberTimeSlots;
  header.numberOfAnalysisBands = 32;
  header.timeStep = timeStep;
  header.sbrProcSmplRate = 44100;
  header.bs_data.limiterBands = 2;
  header.freqBandData.lowSubband = 12;
  header.freqBandData.highSubband = 30;
  header.freqBandData.ov_highSubband = 30;
  header.freqBandData.numMaster = 4;
  header.freqBandData.nNfb = 2;
  header.freqBandData.nInvfBands = 2;
  header.freqBandData.v_k_master[0] = 10;
  header.freqBandData.v_k_master[1] = 14;
  header.freqBandData.v_k_master[2] = 18;
  header.freqBandData.v_k_master[3] = 22;
  header.freqBandData.v_k_master[4] = 30;
  header.freqBandData.freqBandTableNoise[0] = 12;
  header.freqBandData.freqBandTableNoise[1] = 18;
  header.freqBandData.freqBandTableNoise[2] = 30;
  header.freqBandData.freqBandTableLo[0] = 12;
  header.freqBandData.freqBandTableLo[1] = 18;
  header.freqBandData.freqBandTableLo[2] = 30;
  header.freqBandData.freqBandTableHi[0] = 12;
  header.freqBandData.freqBandTableHi[1] = 14;
  header.freqBandData.freqBandTableHi[2] = 18;
  header.freqBandData.freqBandTableHi[3] = 22;
  header.freqBandData.freqBandTableHi[4] = 30;
  header.freqBandData.freqBandTable[0] =
      header.freqBandData.freqBandTableLo;
  header.freqBandData.freqBandTable[1] =
      header.freqBandData.freqBandTableHi;
  header.freqBandData.nSfb[0] = 2;
  header.freqBandData.nSfb[1] = 4;
  return header;
}

}  // namespace

TEST(SbrDecCopyHarmonicSpectrumTest,
     CopiesAdditionalHarmonicPatchDuringNormalStateSync) {
  QmfGrid grid;
  std::array<int, MAX_NUM_PATCHES_HBE> xOverQmf = {0, 8, 10, 14, 18, 0};

  copyHarmonicSpectrum(xOverQmf.data(), grid.realPtrs.data(),
                       grid.imagPtrs.data(), 6, 2, KEEP_STATES_SYNCED_NORMAL);

  EXPECT_EQ(grid.real[4][14], (FIXP_DBL)5010);
  EXPECT_EQ(grid.real[4][17], (FIXP_DBL)5013);
  EXPECT_EQ(grid.imag[7][14], (FIXP_DBL)-8010);
  EXPECT_EQ(grid.imag[7][17], (FIXP_DBL)-8013);
}

TEST(SbrDecCopyHarmonicSpectrumTest,
     CopiesOverlapRowsDuringOutdiffStateSync) {
  QmfGrid grid;
  std::array<int, MAX_NUM_PATCHES_HBE> xOverQmf = {0, 8, 10, 14, 18, 0};

  copyHarmonicSpectrum(xOverQmf.data(), grid.realPtrs.data(),
                       grid.imagPtrs.data(), 6, 2, KEEP_STATES_SYNCED_OUTDIFF);

  EXPECT_EQ(grid.real[0][14], (FIXP_DBL)1010);
  EXPECT_EQ(grid.real[3][17], (FIXP_DBL)4013);
  EXPECT_EQ(grid.imag[0][14], (FIXP_DBL)-1010);
  EXPECT_EQ(grid.imag[3][17], (FIXP_DBL)-4013);
}

TEST(SbrDecCopyHarmonicSpectrumTest, CopiesParityAdjustedPatchChunks) {
  QmfGrid grid;
  std::array<int, MAX_NUM_PATCHES_HBE> xOverQmf = {0, 8, 10, 13, 16, 0};

  copyHarmonicSpectrum(xOverQmf.data(), grid.realPtrs.data(),
                       grid.imagPtrs.data(), 6, 2, KEEP_STATES_SYNCED_NORMAL);

  EXPECT_EQ(grid.real[4][13], (FIXP_DBL)5011);
  EXPECT_EQ(grid.real[4][14], (FIXP_DBL)5012);
  EXPECT_EQ(grid.real[4][15], (FIXP_DBL)5011);
  EXPECT_EQ(grid.imag[7][13], (FIXP_DBL)-8011);
  EXPECT_EQ(grid.imag[7][14], (FIXP_DBL)-8012);
  EXPECT_EQ(grid.imag[7][15], (FIXP_DBL)-8011);
}

TEST(SbrDecCopyHarmonicSpectrumTest, SkipsBandsPastQmfLimit) {
  QmfGrid grid;
  std::array<int, MAX_NUM_PATCHES_HBE> xOverQmf = {0, 50, 60, 63, 66, 0};

  copyHarmonicSpectrum(xOverQmf.data(), grid.realPtrs.data(),
                       grid.imagPtrs.data(), 6, 2, KEEP_STATES_SYNCED_NORMAL);

  EXPECT_EQ(grid.real[4][63], (FIXP_DBL)5062);
  EXPECT_EQ(grid.imag[7][63], (FIXP_DBL)-8062);
}

TEST(SbrDecCopyHarmonicSpectrumTest, CopiesFullChunksBeforeFinalLimitedChunk) {
  QmfGrid grid;
  std::array<int, MAX_NUM_PATCHES_HBE> xOverQmf = {0, 8, 10, 14, 22, 0};

  copyHarmonicSpectrum(xOverQmf.data(), grid.realPtrs.data(),
                       grid.imagPtrs.data(), 6, 2, KEEP_STATES_SYNCED_NORMAL);

  EXPECT_EQ(grid.real[4][14], (FIXP_DBL)5010);
  EXPECT_EQ(grid.real[4][17], (FIXP_DBL)5013);
  EXPECT_EQ(grid.real[4][18], (FIXP_DBL)5010);
  EXPECT_EQ(grid.real[4][21], (FIXP_DBL)5013);
  EXPECT_EQ(grid.imag[7][14], (FIXP_DBL)-8010);
  EXPECT_EQ(grid.imag[7][21], (FIXP_DBL)-8013);
}

TEST(SbrDecCopyHarmonicSpectrumTest, SkipsOutdiffBandsPastQmfLimit) {
  QmfGrid grid;
  std::array<int, MAX_NUM_PATCHES_HBE> xOverQmf = {0, 50, 60, 63, 66, 0};

  copyHarmonicSpectrum(xOverQmf.data(), grid.realPtrs.data(),
                       grid.imagPtrs.data(), 6, 2, KEEP_STATES_SYNCED_OUTDIFF);

  EXPECT_EQ(grid.real[0][63], (FIXP_DBL)1062);
  EXPECT_EQ(grid.imag[3][63], (FIXP_DBL)-4062);
}

TEST(DeleteSbrDecTest, AcceptsZeroInitializedChannel) {
  SBR_CHANNEL channel = {};

  EXPECT_EQ(deleteSbrDec_for_test(&channel), 0);
}

TEST(DeleteSbrDecTest, FreesAllocatedHbeBuffers) {
  SBR_CHANNEL channel = {};
  channel.SbrDec.tmp_memory =
      (FIXP_DBL **)fdkCallocMatrix2D_aligned(2, 2, sizeof(FIXP_DBL));
  channel.SbrDec.hQmfHBESlotsReal = channel.SbrDec.tmp_memory;
  channel.SbrDec.hQmfHBESlotsImag =
      (FIXP_DBL **)fdkCallocMatrix2D_aligned(2, 2, sizeof(FIXP_DBL));
  channel.SbrDec.codecQMFBufferReal =
      (FIXP_DBL **)fdkCallocMatrix2D_aligned(2, 2, sizeof(FIXP_DBL));
  channel.SbrDec.codecQMFBufferImag =
      (FIXP_DBL **)fdkCallocMatrix2D_aligned(2, 2, sizeof(FIXP_DBL));

  ASSERT_NE(channel.SbrDec.tmp_memory, nullptr);
  ASSERT_NE(channel.SbrDec.hQmfHBESlotsImag, nullptr);
  ASSERT_NE(channel.SbrDec.codecQMFBufferReal, nullptr);
  ASSERT_NE(channel.SbrDec.codecQMFBufferImag, nullptr);

  EXPECT_EQ(deleteSbrDec_for_test(&channel), 0);
  EXPECT_EQ(channel.SbrDec.tmp_memory, nullptr);
  EXPECT_EQ(channel.SbrDec.hQmfHBESlotsImag, nullptr);
  EXPECT_EQ(channel.SbrDec.codecQMFBufferReal, nullptr);
  EXPECT_EQ(channel.SbrDec.codecQMFBufferImag, nullptr);
}

TEST(CreateSbrDecTest, InitializesSecondaryLegacyChannelWithSharedTables) {
  SBR_CHANNEL channel = {};
  SBR_HEADER_DATA header = MakeSbrDecHeader();
  TRANSPOSER_SETTINGS settings = {};

  const SBR_ERROR result =
      createSbrDec_for_test(&channel, &header, &settings, 1, 0, 0, 4, 1, 1024);

  ASSERT_EQ(result, SBRDEC_OK);
  EXPECT_EQ(channel.SbrDec.codecFrameSize, 1024);
  EXPECT_EQ(channel.SbrDec.scale_lb, 15);
  EXPECT_EQ(channel.SbrDec.scale_hbe, 15);
  EXPECT_EQ(channel.SbrDec.scale_ov, 15);
  EXPECT_EQ(channel.SbrDec.LppTrans.pSettings, &settings);
  EXPECT_EQ(settings.nCols, 64);
  EXPECT_EQ(settings.overlap, 4);
  EXPECT_EQ(channel.prevFrameData.stopPos, header.numberTimeSlots);
  EXPECT_EQ(deleteSbrDec_for_test(&channel), 0);
}

TEST(CreateSbrDecTest, PropagatesUnsupportedTimeSlotCountFromTransposer) {
  SBR_CHANNEL channel = {};
  SBR_HEADER_DATA header = MakeSbrDecHeader(12, 2);
  TRANSPOSER_SETTINGS settings = {};

  const SBR_ERROR result =
      createSbrDec_for_test(&channel, &header, &settings, 1, 0, 0, 2, 1, 1024);

  EXPECT_EQ(result, SBRDEC_UNSUPPORTED_CONFIG);
  EXPECT_EQ(channel.SbrDec.LppTrans.pSettings, &settings);
  EXPECT_EQ(settings.nCols, 24);
  EXPECT_EQ(settings.overlap, 2);
  EXPECT_EQ(deleteSbrDec_for_test(&channel), 0);
}

TEST(CreateSbrDecTest, AllocatesAndReleasesHarmonicSbrBuffers) {
  SBR_CHANNEL channel = {};
  SBR_HEADER_DATA header = MakeSbrDecHeader(16, 2);
  TRANSPOSER_SETTINGS settings = {};

  const SBR_ERROR result = createSbrDec_for_test(
      &channel, &header, &settings, 1, 0, SBRDEC_USAC_HARMONICSBR, 4, 1, 1024);

  ASSERT_EQ(result, SBRDEC_OK);
  ASSERT_NE(channel.SbrDec.tmp_memory, nullptr);
  EXPECT_EQ(channel.SbrDec.hQmfHBESlotsReal, channel.SbrDec.tmp_memory);
  EXPECT_NE(channel.SbrDec.hQmfHBESlotsImag, nullptr);
  EXPECT_NE(channel.SbrDec.codecQMFBufferReal, nullptr);
  EXPECT_NE(channel.SbrDec.codecQMFBufferImag, nullptr);
  EXPECT_NE(channel.SbrDec.hHBE, nullptr);

  EXPECT_EQ(deleteSbrDec_for_test(&channel), 0);
  EXPECT_EQ(channel.SbrDec.tmp_memory, nullptr);
  EXPECT_EQ(channel.SbrDec.hQmfHBESlotsImag, nullptr);
  EXPECT_EQ(channel.SbrDec.codecQMFBufferReal, nullptr);
  EXPECT_EQ(channel.SbrDec.codecQMFBufferImag, nullptr);
}
