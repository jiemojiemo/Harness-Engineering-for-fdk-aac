#include <array>
#include <cstddef>

#include <gtest/gtest.h>

#include "psdec.h"

namespace {

constexpr FIXP_DBL kUnitSample = static_cast<FIXP_DBL>(1 << 20);

template <size_t Rows, size_t Cols>
std::array<FIXP_DBL*, Rows> MakeMutableRowPointers(
    std::array<std::array<FIXP_DBL, Cols>, Rows>* matrix) {
  std::array<FIXP_DBL*, Rows> pointers = {};
  for (size_t row = 0; row < Rows; ++row) {
    pointers[row] = (*matrix)[row].data();
  }
  return pointers;
}

template <size_t Rows, size_t Cols>
std::array<const FIXP_DBL*, Rows> MakeConstRowPointers(
    const std::array<std::array<FIXP_DBL, Cols>, Rows>& matrix) {
  std::array<const FIXP_DBL*, Rows> pointers = {};
  for (size_t row = 0; row < Rows; ++row) {
    pointers[row] = matrix[row].data();
  }
  return pointers;
}

template <size_t N>
bool AnyNonZero(const std::array<FIXP_DBL, N>& values) {
  for (FIXP_DBL value : values) {
    if (value != static_cast<FIXP_DBL>(0)) {
      return true;
    }
  }
  return false;
}

template <size_t N>
bool ArraysDiffer(const std::array<FIXP_DBL, N>& lhs,
                  const std::array<FIXP_DBL, N>& rhs) {
  for (size_t i = 0; i < N; ++i) {
    if (lhs[i] != rhs[i]) {
      return true;
    }
  }
  return false;
}

class PsDecFixture : public ::testing::Test {
 protected:
  void TearDown() override {
    if (decoder_ != nullptr) {
      EXPECT_EQ(DeletePsDec(&decoder_), 0);
      EXPECT_EQ(decoder_, nullptr);
    }
  }

  void CreateDecoder(int samplesPerFrame = 1024) {
    ASSERT_EQ(CreatePsDec(&decoder_, samplesPerFrame), 0);
    decoder_->specificTo.mpeg.pCoef = &coefficients_;
    decoder_->processSlot = 0;
  }

  void FillMappedParameters(int env, int iidBias) {
    for (int bin = 0; bin < NO_HI_RES_IID_BINS; ++bin) {
      coefficients_.aaIidIndexMapped[env][bin] =
          static_cast<SCHAR>(((bin + iidBias) % 5) - 2);
    }
    coefficients_.aaIidIndexMapped[env][0] = 3;

    for (int bin = 0; bin < NO_HI_RES_ICC_BINS; ++bin) {
      coefficients_.aaIccIndexMapped[env][bin] =
          static_cast<SCHAR>(bin % NO_ICC_STEPS);
    }
  }

  HANDLE_PS_DEC decoder_ = nullptr;
  PS_DEC_COEFFICIENTS coefficients_ = {};
};

TEST(PsDecLifecycleTest, CreatesResetsAndDeletesAcrossSupportedFrameLengths) {
  HANDLE_PS_DEC decoder = nullptr;

  ASSERT_EQ(CreatePsDec(&decoder, 1024), 0);
  ASSERT_NE(decoder, nullptr);
  EXPECT_EQ(decoder->noSubSamples, 32);
  EXPECT_EQ(decoder->noChannels, NO_QMF_CHANNELS);
  EXPECT_EQ(decoder->procFrameBased, -1);
  EXPECT_EQ(decoder->bPsDataAvail[0], ppt_none);
  EXPECT_EQ(decoder->bPsDataAvail[1], ppt_none);

  decoder->psDecodedPrv = 1;
  decoder->specificTo.mpeg.lastUsb = 17;
  decoder->specificTo.mpeg.h21rPrev[0] = kUnitSample;
  decoder->specificTo.mpeg.h22rPrev[0] = kUnitSample;

  ASSERT_EQ(ResetPsDec(decoder), SBRDEC_OK);
  EXPECT_EQ(decoder->specificTo.mpeg.lastUsb, 0);
  EXPECT_EQ(decoder->specificTo.mpeg.h11rPrev[0], FL2FXCONST_DBL(0.5f));
  EXPECT_EQ(decoder->specificTo.mpeg.h12rPrev[0], FL2FXCONST_DBL(0.5f));
  EXPECT_EQ(decoder->specificTo.mpeg.h21rPrev[0], static_cast<FIXP_DBL>(0));
  EXPECT_EQ(decoder->specificTo.mpeg.h22rPrev[0], static_cast<FIXP_DBL>(0));

  ASSERT_EQ(CreatePsDec(&decoder, 960), 0);
  EXPECT_EQ(decoder->noSubSamples, 30);

  EXPECT_EQ(DeletePsDec(&decoder), 0);
  EXPECT_EQ(decoder, nullptr);
  EXPECT_EQ(DeletePsDec(&decoder), -1);
}

TEST(PsDecLifecycleTest, RejectsUnsupportedFrameLength) {
  HANDLE_PS_DEC decoder = nullptr;

  EXPECT_EQ(CreatePsDec(&decoder, 512), -1);
  EXPECT_EQ(decoder, nullptr);
}

TEST_F(PsDecFixture,
       PreparePsProcessingOnlyConsumesDelayWhenSwitchingFromFrameMode) {
  CreateDecoder();

  std::array<std::array<FIXP_DBL, NO_QMF_BANDS_HYBRID20>, HYBRID_FILTER_DELAY>
      realBands = {};
  std::array<std::array<FIXP_DBL, NO_QMF_BANDS_HYBRID20>, HYBRID_FILTER_DELAY>
      imagBands = {};

  for (size_t row = 0; row < realBands.size(); ++row) {
    for (int band = 0; band < NO_QMF_BANDS_HYBRID20; ++band) {
      realBands[row][band] = static_cast<FIXP_DBL>((row + band + 1) * kUnitSample);
      imagBands[row][band] = static_cast<FIXP_DBL>((row + 1) * (band + 1) * (kUnitSample >> 1));
    }
  }

  const auto realPtrs = MakeConstRowPointers(realBands);
  const auto imagPtrs = MakeConstRowPointers(imagBands);

  decoder_->procFrameBased = 0;
  PreparePsProcessing(decoder_, realPtrs.data(), imagPtrs.data(), 0);
  EXPECT_EQ(decoder_->procFrameBased, 0);

  decoder_->procFrameBased = 1;
  PreparePsProcessing(decoder_, realPtrs.data(), imagPtrs.data(), 0);
  EXPECT_EQ(decoder_->procFrameBased, 0);
}

TEST_F(PsDecFixture, InitSlotBasedRotationHandlesCoarseAndFineIidTables) {
  CreateDecoder();

  auto& bsData = decoder_->bsData[0].mpeg;
  bsData.aEnvStartStop[0] = 0;
  bsData.aEnvStartStop[1] = 4;
  FillMappedParameters(0, 1);

  bsData.bFineIidQ = 0;
  const FIXP_DBL initialPrev = decoder_->specificTo.mpeg.h11rPrev[0];
  initSlotBasedRotation(decoder_, 0, NO_QMF_CHANNELS);

  EXPECT_EQ(coefficients_.H11r[0], initialPrev);
  EXPECT_NE(coefficients_.DeltaH11r[0], static_cast<FIXP_DBL>(0));
  const FIXP_DBL coarsePrev = decoder_->specificTo.mpeg.h11rPrev[0];
  EXPECT_NE(coarsePrev, initialPrev);

  bsData.bFineIidQ = 1;
  FillMappedParameters(0, 3);
  initSlotBasedRotation(decoder_, 0, NO_QMF_CHANNELS);

  EXPECT_EQ(coefficients_.H11r[0], coarsePrev);
  EXPECT_NE(decoder_->specificTo.mpeg.h11rPrev[0], coarsePrev);
}

TEST_F(PsDecFixture, ApplyPsSlotUpdatesCoefficientsAndProducesStereoOutput) {
  CreateDecoder();

  auto& bsData = decoder_->bsData[0].mpeg;
  bsData.aEnvStartStop[0] = 0;
  bsData.aEnvStartStop[1] = 4;
  bsData.bFineIidQ = 0;
  FillMappedParameters(0, 2);
  initSlotBasedRotation(decoder_, 0, NO_QMF_CHANNELS);

  std::array<std::array<FIXP_DBL, NO_QMF_CHANNELS>, HYBRID_FILTER_DELAY + 1>
      realBands = {};
  std::array<std::array<FIXP_DBL, NO_QMF_CHANNELS>, HYBRID_FILTER_DELAY + 1>
      imagBands = {};
  for (size_t row = 0; row < realBands.size(); ++row) {
    for (int band = 0; band < NO_QMF_CHANNELS; ++band) {
      realBands[row][band] =
          static_cast<FIXP_DBL>((row + band + 1) * (kUnitSample >> 2));
      imagBands[row][band] =
          static_cast<FIXP_DBL>((row + 1) * ((band % 5) + 1) * (kUnitSample >> 3));
    }
  }

  std::array<FIXP_DBL, NO_QMF_CHANNELS> rightReal = {};
  std::array<FIXP_DBL, NO_QMF_CHANNELS> rightImag = {};
  const auto leftRealBefore = realBands[0];
  const auto leftImagBefore = imagBands[0];

  auto realPtrs = MakeMutableRowPointers(&realBands);
  auto imagPtrs = MakeMutableRowPointers(&imagBands);

  const FIXP_DBL previousH11 = coefficients_.H11r[0];
  const FIXP_DBL deltaH11 = coefficients_.DeltaH11r[0];

  ApplyPsSlot(decoder_, realPtrs.data(), imagPtrs.data(), rightReal.data(),
              rightImag.data(), 0, 0, 0, 5, 8);

  EXPECT_EQ(coefficients_.H11r[0], previousH11 + deltaH11);
  EXPECT_TRUE(AnyNonZero(rightReal));
  EXPECT_TRUE(AnyNonZero(rightImag));
  EXPECT_TRUE(ArraysDiffer(realBands[0], leftRealBefore));
  EXPECT_TRUE(ArraysDiffer(imagBands[0], leftImagBefore));
}

}  // namespace
