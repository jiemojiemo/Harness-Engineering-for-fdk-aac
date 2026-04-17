#include <array>

#include <gtest/gtest.h>

#include "ps_main.h"
#include "ps_encode.h"

namespace {

constexpr int kHybridBands = 71;

class PsEncodeFixture : public ::testing::Test {
 protected:
  void SetUp() override {
    ASSERT_EQ(FDKsbrEnc_CreatePSEncode(&handle_), PSENC_OK);
    ASSERT_NE(handle_, nullptr);

    for (int env = 0; env < HYBRID_FRAMESIZE; ++env) {
      for (int ch = 0; ch < MAX_PS_CHANNELS; ++ch) {
        hybridPtrs_[env][ch][0] = real_[env][ch].data();
        hybridPtrs_[env][ch][1] = imag_[env][ch].data();
      }
    }
  }

  void TearDown() override { EXPECT_EQ(FDKsbrEnc_DestroyPSEncode(&handle_), PSENC_OK); }

  void FillHybridData(FIXP_DBL leftReal, FIXP_DBL rightReal) {
    for (int env = 0; env < HYBRID_FRAMESIZE; ++env) {
      for (int band = 0; band < kHybridBands; ++band) {
        real_[env][0][band] = leftReal + (band << 10);
        imag_[env][0][band] = leftReal / 2 + (env << 9);
        real_[env][1][band] = rightReal + (band << 10);
        imag_[env][1][band] = rightReal / 2 + (env << 9);
      }
    }
  }

  HANDLE_PS_ENCODE handle_ = nullptr;
  std::array<std::array<std::array<FIXP_DBL, kHybridBands>, MAX_PS_CHANNELS>,
             HYBRID_FRAMESIZE>
      real_{};
  std::array<std::array<std::array<FIXP_DBL, kHybridBands>, MAX_PS_CHANNELS>,
             HYBRID_FRAMESIZE>
      imag_{};
  FIXP_DBL* hybridPtrs_[HYBRID_FRAMESIZE][MAX_PS_CHANNELS][2] = {};
};

TEST(PsEncodeLifecycleTest, CreateAndDestroyValidateHandlePointers) {
  HANDLE_PS_ENCODE handle = nullptr;

  EXPECT_EQ(FDKsbrEnc_CreatePSEncode(nullptr), PSENC_INVALID_HANDLE);
  EXPECT_EQ(FDKsbrEnc_CreatePSEncode(&handle), PSENC_OK);
  ASSERT_NE(handle, nullptr);
  EXPECT_EQ(FDKsbrEnc_DestroyPSEncode(nullptr), PSENC_OK);
  EXPECT_EQ(FDKsbrEnc_DestroyPSEncode(&handle), PSENC_OK);
  EXPECT_EQ(handle, nullptr);
}

TEST(PsEncodeInitTest, RejectsNullHandle) {
  EXPECT_EQ(FDKsbrEnc_InitPSEncode(nullptr, PS_BANDS_COARSE,
                                   FL2FXCONST_DBL(0.1f)),
            PSENC_INVALID_HANDLE);
}

TEST_F(PsEncodeFixture, InitConfiguresCoarseBandMode) {
  ASSERT_EQ(FDKsbrEnc_InitPSEncode(handle_, PS_BANDS_COARSE,
                                   FL2FXCONST_DBL(0.25f)),
            PSENC_OK);
  EXPECT_EQ(handle_->psEncMode, PS_BANDS_COARSE);
  EXPECT_EQ(handle_->nQmfIidGroups, QMF_GROUPS_LO_RES);
  EXPECT_EQ(handle_->nSubQmfIidGroups, SUBQMF_GROUPS_LO_RES);
  EXPECT_EQ(handle_->iidQuantErrorThreshold, FL2FXCONST_DBL(0.25f));
}

TEST_F(PsEncodeFixture, InitConfiguresMidBandMode) {
  ASSERT_EQ(FDKsbrEnc_InitPSEncode(handle_, PS_BANDS_MID,
                                   FL2FXCONST_DBL(0.125f)),
            PSENC_OK);
  EXPECT_EQ(handle_->psEncMode, PS_BANDS_MID);
  EXPECT_EQ(handle_->iidGroupBorders[0], 0);
  EXPECT_EQ(handle_->iidGroupBorders[QMF_GROUPS_LO_RES + SUBQMF_GROUPS_LO_RES],
            71);
}

TEST_F(PsEncodeFixture, InitRejectsUnknownBandMode) {
  EXPECT_EQ(FDKsbrEnc_InitPSEncode(handle_, static_cast<PS_BANDS>(99),
                                   FL2FXCONST_DBL(0.125f)),
            PSENC_INIT_ERROR);
}

TEST_F(PsEncodeFixture,
       EncodeEmitsHeaderOnFirstFrameAndSuppressesRedundantFollowUpFrame) {
  PS_OUT firstFrame = {};
  PS_OUT secondFrame = {};
  UCHAR dynBandScale[PS_MAX_BANDS] = {};

  FillHybridData(FL2FXCONST_DBL(0.20f), FL2FXCONST_DBL(0.10f));

  ASSERT_EQ(FDKsbrEnc_InitPSEncode(handle_, PS_BANDS_MID,
                                   FL2FXCONST_DBL(0.125f)),
            PSENC_OK);

  ASSERT_EQ(FDKsbrEnc_PSEncode(handle_, &firstFrame, dynBandScale, 4,
                               hybridPtrs_, HYBRID_FRAMESIZE, 1),
            PSENC_OK);
  EXPECT_EQ(firstFrame.enablePSHeader, 1);
  EXPECT_GT(firstFrame.nEnvelopes, 0);
  EXPECT_EQ(firstFrame.frameClass, 0);
  EXPECT_EQ(firstFrame.enableIpdOpd, 0);
  EXPECT_EQ(firstFrame.frameBorder[firstFrame.nEnvelopes - 1], HYBRID_FRAMESIZE);

  ASSERT_EQ(FDKsbrEnc_PSEncode(handle_, &secondFrame, dynBandScale, 4,
                               hybridPtrs_, HYBRID_FRAMESIZE, 0),
            PSENC_OK);
  EXPECT_EQ(secondFrame.enablePSHeader, 0);
  EXPECT_EQ(secondFrame.nEnvelopes, 0);
}

}  // namespace
