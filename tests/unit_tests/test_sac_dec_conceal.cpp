#include <array>

#include <gtest/gtest.h>

#include "sac_dec_conceal.h"

namespace {

constexpr int kStartBand = 1;
constexpr int kStopBand = 4;
constexpr int kNumBands = MAX_PARAMETER_BANDS;
constexpr int kNumParamSets = 2;

struct SpatialConcealApplyBuffers {
  std::array<std::array<SCHAR, kNumBands>, kNumParamSets> diffStorage{};
  std::array<SCHAR*, kNumParamSets> diffPtrs{};
  SCHAR cmpIdxData[kNumParamSets][kNumBands] = {};
  std::array<SCHAR, kNumBands> idxPrev{};
  std::array<SCHAR, kNumParamSets> dataMode{};

  SpatialConcealApplyBuffers() {
    for (int i = 0; i < kNumParamSets; ++i) {
      diffPtrs[i] = diffStorage[i].data();
    }
  }
};

SpatialDecConcealmentInfo MakeInfo(SpatialDecConcealmentState state) {
  SpatialDecConcealmentInfo info{};
  info.concealState = state;
  info.concealParams.method = MPEGS_CONCEAL_DEFAULT_METHOD;
  info.concealParams.numKeepFrames = MPEGS_CONCEAL_DEFAULT_NUM_KEEP_FRAMES;
  info.concealParams.numFadeOutFrames = MPEGS_CONCEAL_DEFAULT_FADE_OUT_SLOPE_LENGTH;
  info.concealParams.numFadeInFrames = MPEGS_CONCEAL_DEFAULT_FADE_IN_SLOPE_LENGTH;
  info.concealParams.numReleaseFrames = MPEGS_CONCEAL_DEFAULT_NUM_RELEASE_FRAMES;
  return info;
}

void FillApplyBuffers(SpatialConcealApplyBuffers& buffers) {
  for (int set = 0; set < kNumParamSets; ++set) {
    buffers.dataMode[set] = -1;
    for (int band = 0; band < kNumBands; ++band) {
      buffers.diffStorage[set][band] = static_cast<SCHAR>(40 + set + band);
      buffers.cmpIdxData[set][band] = static_cast<SCHAR>(10 * (set + 1) + band);
    }
  }

  for (int band = 0; band < kNumBands; ++band) {
    buffers.idxPrev[band] = static_cast<SCHAR>(60 + band);
  }
}

TEST(SpatialDecConcealmentInitTest, ResetsStateAndParametersSelectedByFlags) {
  SpatialDecConcealmentInfo info{};
  info.concealState = SpatialDecConcealState_FadeFromDefault;
  info.concealParams.method = SAC_DEC_CONCEAL_WITH_ZERO_VALUED_OUTPUT;
  info.concealParams.numKeepFrames = 1;
  info.concealParams.numFadeOutFrames = 2;
  info.concealParams.numFadeInFrames = 3;
  info.concealParams.numReleaseFrames = 4;

  SpatialDecConcealment_Init(&info, MPEGS_CONCEAL_RESET_STATE);
  EXPECT_EQ(info.concealState, SpatialDecConcealState_Init);
  EXPECT_EQ(info.concealParams.method, SAC_DEC_CONCEAL_WITH_ZERO_VALUED_OUTPUT);

  SpatialDecConcealment_Init(&info, MPEGS_CONCEAL_RESET_PARAMETER);
  EXPECT_EQ(info.concealState, SpatialDecConcealState_Init);
  EXPECT_EQ(info.concealParams.method, MPEGS_CONCEAL_DEFAULT_METHOD);
  EXPECT_EQ(info.concealParams.numKeepFrames, MPEGS_CONCEAL_DEFAULT_NUM_KEEP_FRAMES);
  EXPECT_EQ(info.concealParams.numFadeOutFrames,
            MPEGS_CONCEAL_DEFAULT_FADE_OUT_SLOPE_LENGTH);
  EXPECT_EQ(info.concealParams.numFadeInFrames,
            MPEGS_CONCEAL_DEFAULT_FADE_IN_SLOPE_LENGTH);
  EXPECT_EQ(info.concealParams.numReleaseFrames,
            MPEGS_CONCEAL_DEFAULT_NUM_RELEASE_FRAMES);
}

TEST(SpatialDecConcealmentApplyTest, InitStateSetsDefaultDataModeAndClearsDiffData) {
  SpatialConcealApplyBuffers buffers;
  FillApplyBuffers(buffers);

  SpatialDecConcealmentInfo info = MakeInfo(SpatialDecConcealState_Init);
  EXPECT_EQ(SpatialDecConcealment_Apply(&info, buffers.cmpIdxData,
                                        buffers.diffPtrs.data(), buffers.idxPrev.data(),
                                        buffers.dataMode.data(), kStartBand, kStopBand, 9,
                                        0, kNumParamSets),
            0);
  EXPECT_EQ(buffers.dataMode[0], 0);
  EXPECT_EQ(buffers.dataMode[1], 0);
  EXPECT_EQ(buffers.diffStorage[0][kStartBand], 0);
  EXPECT_EQ(buffers.diffStorage[1][kStopBand - 1], 0);
  EXPECT_EQ(buffers.idxPrev[kStartBand], 61);
}

TEST(SpatialDecConcealmentApplyTest, OkStateLeavesBandsAndModesUnchanged) {
  SpatialConcealApplyBuffers buffers;
  FillApplyBuffers(buffers);

  SpatialDecConcealmentInfo info = MakeInfo(SpatialDecConcealState_Ok);
  EXPECT_EQ(SpatialDecConcealment_Apply(&info, buffers.cmpIdxData, nullptr,
                                        buffers.idxPrev.data(), buffers.dataMode.data(),
                                        kStartBand, kStopBand, 9, 0, kNumParamSets),
            0);
  EXPECT_EQ(buffers.dataMode[0], -1);
  EXPECT_EQ(buffers.dataMode[1], -1);
  EXPECT_EQ(buffers.idxPrev[kStartBand], 61);
  EXPECT_EQ(buffers.idxPrev[kStopBand - 1], 63);
}

TEST(SpatialDecConcealmentApplyTest, KeepStateSetsKeepDataModeWithoutChangingBands) {
  SpatialConcealApplyBuffers buffers;
  FillApplyBuffers(buffers);

  SpatialDecConcealmentInfo info = MakeInfo(SpatialDecConcealState_Keep);
  EXPECT_EQ(SpatialDecConcealment_Apply(&info, buffers.cmpIdxData,
                                        buffers.diffPtrs.data(), buffers.idxPrev.data(),
                                        buffers.dataMode.data(), kStartBand, kStopBand, 9,
                                        0, kNumParamSets),
            0);
  EXPECT_EQ(buffers.dataMode[0], 1);
  EXPECT_EQ(buffers.dataMode[1], 1);
  EXPECT_EQ(buffers.idxPrev[kStartBand], 61);
  EXPECT_EQ(buffers.idxPrev[kStopBand - 1], 63);
}

TEST(SpatialDecConcealmentApplyTest, DefaultStateReplacesBandsWithDefaultValue) {
  SpatialConcealApplyBuffers buffers;
  FillApplyBuffers(buffers);

  SpatialDecConcealmentInfo info = MakeInfo(SpatialDecConcealState_Default);
  EXPECT_EQ(SpatialDecConcealment_Apply(&info, buffers.cmpIdxData,
                                        buffers.diffPtrs.data(), buffers.idxPrev.data(),
                                        buffers.dataMode.data(), kStartBand, kStopBand, -7,
                                        0, kNumParamSets),
            1);
  EXPECT_EQ(buffers.idxPrev[kStartBand], -7);
  EXPECT_EQ(buffers.idxPrev[kStartBand + 1], -7);
  EXPECT_EQ(buffers.idxPrev[kStopBand - 1], -7);
  EXPECT_EQ(buffers.dataMode[0], 1);
}

TEST(SpatialDecConcealmentApplyTest, FadesToAndFromDefaultUsingFixedPointBlend) {
  SpatialConcealApplyBuffers buffers;
  FillApplyBuffers(buffers);

  SpatialDecConcealmentInfo fadeOutInfo = MakeInfo(SpatialDecConcealState_FadeToDefault);
  fadeOutInfo.cntStateFrames = 1;
  fadeOutInfo.concealParams.numFadeOutFrames = 3;
  const FIXP_DBL fadeOutFac =
      fDivNorm(fadeOutInfo.cntStateFrames + 1, fadeOutInfo.concealParams.numFadeOutFrames + 1);
  const SCHAR fadeOutExpected =
      static_cast<SCHAR>(fMultI(fadeOutFac, static_cast<int>(-5 - buffers.idxPrev[kStartBand])) +
                         buffers.idxPrev[kStartBand]);

  EXPECT_EQ(SpatialDecConcealment_Apply(&fadeOutInfo, buffers.cmpIdxData,
                                        buffers.diffPtrs.data(), buffers.idxPrev.data(),
                                        buffers.dataMode.data(), kStartBand, kStopBand, -5,
                                        0, kNumParamSets),
            1);
  EXPECT_EQ(buffers.idxPrev[kStartBand], fadeOutExpected);
  EXPECT_EQ(buffers.dataMode[0], 1);
  EXPECT_EQ(buffers.diffStorage[0][kStartBand], 0);

  FillApplyBuffers(buffers);
  SpatialDecConcealmentInfo fadeInInfo = MakeInfo(SpatialDecConcealState_FadeFromDefault);
  fadeInInfo.cntValidFrames = 1;
  fadeInInfo.concealParams.numFadeInFrames = 3;
  const FIXP_DBL fadeInFac =
      fDivNorm(fadeInInfo.cntValidFrames + 1, fadeInInfo.concealParams.numFadeInFrames + 1);
  const SCHAR fadeInExpected = static_cast<SCHAR>(
      fMultI(fadeInFac, buffers.cmpIdxData[kNumParamSets - 1][kStartBand] - 6) + 6);

  EXPECT_EQ(SpatialDecConcealment_Apply(&fadeInInfo, buffers.cmpIdxData,
                                        buffers.diffPtrs.data(), buffers.idxPrev.data(),
                                        buffers.dataMode.data(), kStartBand, kStopBand, 6, 0,
                                        kNumParamSets),
            1);
  EXPECT_EQ(buffers.idxPrev[kStartBand], fadeInExpected);
  EXPECT_EQ(buffers.dataMode[1], 1);
  EXPECT_EQ(buffers.diffStorage[1][kStopBand - 1], 0);
}

TEST(SpatialDecConcealmentUpdateStateTest, InitStateTransitionsToOkForValidFrame) {
  SpatialDecConcealmentInfo info = MakeInfo(SpatialDecConcealState_Init);

  SpatialDecConcealment_UpdateState(&info, 1);
  EXPECT_EQ(info.concealState, SpatialDecConcealState_Ok);
  EXPECT_EQ(info.cntStateFrames, 0u);
  EXPECT_EQ(info.cntValidFrames, 1u);
}

TEST(SpatialDecConcealmentUpdateStateTest,
     KeepStateReachesFadeToDefaultAfterConfiguredInvalidFrames) {
  SpatialDecConcealmentInfo info = MakeInfo(SpatialDecConcealState_Ok);
  info.concealParams.numKeepFrames = 2;
  info.concealParams.numFadeOutFrames = 2;

  SpatialDecConcealment_UpdateState(&info, 0);
  EXPECT_EQ(info.concealState, SpatialDecConcealState_Keep);
  EXPECT_EQ(info.cntStateFrames, 0u);
  EXPECT_EQ(info.cntValidFrames, 0u);

  SpatialDecConcealment_UpdateState(&info, 0);
  EXPECT_EQ(info.concealState, SpatialDecConcealState_Keep);
  EXPECT_EQ(info.cntStateFrames, 1u);

  SpatialDecConcealment_UpdateState(&info, 0);
  EXPECT_EQ(info.concealState, SpatialDecConcealState_FadeToDefault);
  EXPECT_EQ(info.cntStateFrames, 0u);
}

TEST(SpatialDecConcealmentUpdateStateTest,
     FadeToDefaultStateTransitionsToDefaultAfterFadeOutLength) {
  SpatialDecConcealmentInfo info = MakeInfo(SpatialDecConcealState_FadeToDefault);
  info.concealParams.numFadeOutFrames = 2;
  info.cntStateFrames = 0;

  SpatialDecConcealment_UpdateState(&info, 0);
  EXPECT_EQ(info.concealState, SpatialDecConcealState_FadeToDefault);
  EXPECT_EQ(info.cntStateFrames, 1u);

  SpatialDecConcealment_UpdateState(&info, 0);
  EXPECT_EQ(info.concealState, SpatialDecConcealState_Default);
}

TEST(SpatialDecConcealmentUpdateStateTest,
     DefaultStateTransitionsToFadeFromDefaultForValidFrameWhenFadeInEnabled) {
  SpatialDecConcealmentInfo info = MakeInfo(SpatialDecConcealState_Default);
  info.concealParams.numFadeInFrames = 2;

  SpatialDecConcealment_UpdateState(&info, 1);
  EXPECT_EQ(info.concealState, SpatialDecConcealState_FadeFromDefault);
  EXPECT_EQ(info.cntValidFrames, 0u);
}

TEST(SpatialDecConcealmentUpdateStateTest,
     FadeFromDefaultStateTransitionsToOkAfterEnoughValidFrames) {
  SpatialDecConcealmentInfo info = MakeInfo(SpatialDecConcealState_FadeFromDefault);
  info.concealParams.numFadeInFrames = 2;
  info.cntValidFrames = 0;

  SpatialDecConcealment_UpdateState(&info, 1);
  EXPECT_EQ(info.concealState, SpatialDecConcealState_Ok);
  EXPECT_EQ(info.cntValidFrames, 2u);
}

TEST(SpatialDecConcealmentUpdateStateTest, UsesDirectTransitionsWhenFadeLengthsAreZero) {
  SpatialDecConcealmentInfo info = MakeInfo(SpatialDecConcealState_Keep);
  info.concealParams.numKeepFrames = 1;
  info.concealParams.numFadeOutFrames = 0;
  info.concealParams.numFadeInFrames = 0;

  SpatialDecConcealment_UpdateState(&info, 0);
  EXPECT_EQ(info.concealState, SpatialDecConcealState_Default);

  SpatialDecConcealment_UpdateState(&info, 1);
  EXPECT_EQ(info.concealState, SpatialDecConcealState_Ok);

  info.concealState = SpatialDecConcealState_FadeFromDefault;
  info.cntValidFrames = 0;
  SpatialDecConcealment_UpdateState(&info, 0);
  EXPECT_EQ(info.concealState, SpatialDecConcealState_FadeToDefault);
  EXPECT_EQ(info.cntStateFrames, 0u);
}

TEST(SpatialDecConcealmentSetParamTest, ValidatesValuesAndHandlesNullInfo) {
  SpatialDecConcealmentInfo info = MakeInfo(SpatialDecConcealState_Init);

  EXPECT_EQ(SpatialDecConcealment_SetParam(&info, SAC_DEC_CONCEAL_METHOD,
                                           SAC_DEC_CONCEAL_WITH_ZERO_VALUED_OUTPUT),
            MPS_OK);
  EXPECT_EQ(info.concealParams.method, SAC_DEC_CONCEAL_WITH_ZERO_VALUED_OUTPUT);

  EXPECT_EQ(SpatialDecConcealment_SetParam(&info, SAC_DEC_CONCEAL_NUM_KEEP_FRAMES, 4),
            MPS_OK);
  EXPECT_EQ(info.concealParams.numKeepFrames, 4u);
  EXPECT_EQ(SpatialDecConcealment_SetParam(&info, SAC_DEC_CONCEAL_FADE_OUT_SLOPE_LENGTH, 3),
            MPS_OK);
  EXPECT_EQ(info.concealParams.numFadeOutFrames, 3u);
  EXPECT_EQ(SpatialDecConcealment_SetParam(&info, SAC_DEC_CONCEAL_FADE_IN_SLOPE_LENGTH, 2),
            MPS_OK);
  EXPECT_EQ(info.concealParams.numFadeInFrames, 2u);
  EXPECT_EQ(SpatialDecConcealment_SetParam(&info, SAC_DEC_CONCEAL_NUM_RELEASE_FRAMES, 1),
            MPS_OK);
  EXPECT_EQ(info.concealParams.numReleaseFrames, 1u);

  EXPECT_EQ(SpatialDecConcealment_SetParam(nullptr, SAC_DEC_CONCEAL_METHOD,
                                           SAC_DEC_CONCEAL_BY_FADING_PARAMETERS),
            MPS_INVALID_HANDLE);
  EXPECT_EQ(SpatialDecConcealment_SetParam(&info, SAC_DEC_CONCEAL_METHOD, 99),
            MPS_INVALID_PARAMETER);
  EXPECT_EQ(SpatialDecConcealment_SetParam(&info, SAC_DEC_CONCEAL_NUM_KEEP_FRAMES, -1),
            MPS_INVALID_PARAMETER);
  EXPECT_EQ(SpatialDecConcealment_SetParam(&info, SAC_DEC_CONCEAL_FADE_OUT_SLOPE_LENGTH, -1),
            MPS_INVALID_PARAMETER);
  EXPECT_EQ(SpatialDecConcealment_SetParam(&info, SAC_DEC_CONCEAL_FADE_IN_SLOPE_LENGTH, -1),
            MPS_INVALID_PARAMETER);
  EXPECT_EQ(SpatialDecConcealment_SetParam(&info, SAC_DEC_CONCEAL_NUM_RELEASE_FRAMES, -1),
            MPS_INVALID_PARAMETER);
  EXPECT_EQ(SpatialDecConcealment_SetParam(
                &info, static_cast<SAC_DEC_CONCEAL_PARAM>(99), 0),
            MPS_INVALID_PARAMETER);
}

}  // namespace
