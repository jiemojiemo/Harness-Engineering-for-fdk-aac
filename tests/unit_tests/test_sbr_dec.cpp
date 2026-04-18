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
