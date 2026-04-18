#include <algorithm>
#include <array>

#include <gtest/gtest.h>

#define CConcealment_InitCommonData CConcealment_InitCommonData_for_test
#define CConcealment_InitChannelData CConcealment_InitChannelData_for_test
#define CConcealment_GetMethod CConcealment_GetMethod_for_test
#define CConcealment_GetDelay CConcealment_GetDelay_for_test
#define CConcealment_SetParams CConcealment_SetParams_for_test
#define CConcealment_GetState CConcealment_GetState_for_test
#define CConcealment_SetAttenuation CConcealment_SetAttenuation_for_test
#define CConcealment_Store CConcealment_Store_for_test
#define CConcealment_Apply CConcealment_Apply_for_test
#define CConcealment_GetLastFrameOk CConcealment_GetLastFrameOk_for_test
#define CConcealment_TDFading CConcealment_TDFading_for_test
#include "../../libAACdec/src/conceal.cpp"
#undef CConcealment_InitCommonData
#undef CConcealment_InitChannelData
#undef CConcealment_GetMethod
#undef CConcealment_GetDelay
#undef CConcealment_SetParams
#undef CConcealment_GetState
#undef CConcealment_SetAttenuation
#undef CConcealment_Store
#undef CConcealment_Apply
#undef CConcealment_GetLastFrameOk
#undef CConcealment_TDFading

namespace {

struct SpectrumChannel {
  CAacDecoderChannelInfo channel = {};
  CAacDecoderStaticChannelInfo staticInfo = {};
  std::array<FIXP_DBL, 1024> spectrum = {};

  SpectrumChannel() {
    channel.pSpectralCoefficient = spectrum.data();
    channel.renderMode = AACDEC_RENDER_IMDCT;
    channel.icsInfo.WindowGroups = 1;
    channel.icsInfo.WindowGroupLength[0] = 1;
    channel.icsInfo.WindowSequence = BLOCK_LONG;
    channel.icsInfo.WindowShape = 0;
  }
};

struct SamplingTables {
  std::array<SHORT, 5> longOffsets = {0, 4, 8, 12, 16};
  std::array<SHORT, 5> shortOffsets = {0, 1, 2, 3, 4};
  SamplingRateInfo info = {};

  SamplingTables() {
    info.ScaleFactorBands_Long = longOffsets.data();
    info.ScaleFactorBands_Short = shortOffsets.data();
    info.NumberOfScaleFactorBands_Long =
        static_cast<UCHAR>(longOffsets.size() - 1);
    info.NumberOfScaleFactorBands_Short =
        static_cast<UCHAR>(shortOffsets.size() - 1);
    info.samplingRate = 48000;
  }
};

CConcealParams MakeParams(CConcealmentMethod method = ConcealMethodInter) {
  CConcealParams params = {};
  CConcealment_InitCommonData_for_test(&params);
  params.method = method;
  return params;
}

CConcealmentInfo MakeInfo(CConcealParams& params) {
  CConcealmentInfo info = {};
  CConcealment_InitChannelData_for_test(&info, &params, AACDEC_RENDER_IMDCT,
                                        1024);
  return info;
}

TEST(ConcealInitTest, DefaultsAndNullQueriesUseDocumentedFallbacks) {
  CConcealment_InitCommonData_for_test(nullptr);

  CConcealParams params = {};
  CConcealment_InitCommonData_for_test(&params);

  EXPECT_EQ(params.method, ConcealMethodInter);
  EXPECT_EQ(params.numFadeOutFrames, 6);
  EXPECT_EQ(params.numFadeInFrames, 5);
  EXPECT_EQ(params.numMuteReleaseFrames, 0);
  EXPECT_EQ(params.comfortNoiseLevel, static_cast<FIXP_DBL>(0x100000));
  EXPECT_GT(params.fadeOutFactor[0], params.fadeOutFactor[1]);
  EXPECT_EQ(params.fadeInFactor[0], params.fadeOutFactor[0]);
  EXPECT_EQ(CConcealment_GetMethod_for_test(&params), ConcealMethodInter);
  EXPECT_EQ(CConcealment_GetMethod_for_test(nullptr), ConcealMethodNone);
  EXPECT_EQ(CConcealment_GetDelay_for_test(&params), 1u);

  params.method = ConcealMethodMute;
  EXPECT_EQ(CConcealment_GetDelay_for_test(&params), 0u);
  EXPECT_EQ(CConcealment_GetDelay_for_test(nullptr), 0u);
}

TEST(ConcealInitTest, ChannelInitClearsPersistentState) {
  CConcealParams params = MakeParams();
  CConcealmentInfo info = {};
  std::fill(std::begin(info.spectralCoefficient),
            std::end(info.spectralCoefficient), static_cast<FIXP_CNCL>(7));
  std::fill(std::begin(info.specScale), std::end(info.specScale),
            static_cast<SHORT>(3));

  CConcealment_InitChannelData_for_test(&info, &params, AACDEC_RENDER_LPD,
                                        1024);

  EXPECT_EQ(info.pConcealParams, &params);
  EXPECT_EQ(info.lastRenderMode, AACDEC_RENDER_LPD);
  EXPECT_EQ(info.windowShape, CONCEAL_NOT_DEFINED);
  EXPECT_EQ(info.windowSequence, BLOCK_LONG);
  EXPECT_EQ(info.concealState, ConcealState_Ok);
  EXPECT_EQ(info.prevFrameOk[0], 1);
  EXPECT_EQ(info.prevFrameOk[1], 1);
  EXPECT_EQ(info.fade_old, static_cast<FIXP_DBL>(MAXVAL_DBL));
  EXPECT_EQ(info.spectralCoefficient[0], 0);
  EXPECT_EQ(info.specScale[0], 0);
  EXPECT_EQ(CConcealment_GetState_for_test(&info), ConcealState_Ok);
  EXPECT_EQ(CConcealment_GetState_for_test(nullptr), ConcealState_Ok);
  EXPECT_EQ(CConcealment_GetLastFrameOk_for_test(&info, 0), 1);
  EXPECT_EQ(CConcealment_GetLastFrameOk_for_test(nullptr, 1), 1);
}

TEST(ConcealParamsTest, SetParamsAcceptsSpecifiedValuesAndRejectsBounds) {
  CConcealParams params = MakeParams();

  EXPECT_EQ(CConcealment_SetParams_for_test(
                &params, ConcealMethodNoise, 3, 4, 5,
                static_cast<FIXP_DBL>(FL2FXCONST_DBL(0.25f))),
            AAC_DEC_OK);
  EXPECT_EQ(params.method, ConcealMethodNoise);
  EXPECT_EQ(params.numFadeOutFrames, 3);
  EXPECT_EQ(params.numFadeInFrames, 4);
  EXPECT_EQ(params.numMuteReleaseFrames, 5);
  EXPECT_EQ(params.comfortNoiseLevel,
            static_cast<FIXP_DBL>(FL2FXCONST_DBL(0.25f)));

  EXPECT_EQ(CConcealment_SetParams_for_test(
                nullptr, ConcealMethodInter, AACDEC_CONCEAL_PARAM_NOT_SPECIFIED,
                AACDEC_CONCEAL_PARAM_NOT_SPECIFIED,
                AACDEC_CONCEAL_PARAM_NOT_SPECIFIED,
                static_cast<FIXP_DBL>(AACDEC_CONCEAL_PARAM_NOT_SPECIFIED)),
            AAC_DEC_INVALID_HANDLE);
  EXPECT_EQ(CConcealment_SetParams_for_test(
                &params, ConcealMethodTonal, AACDEC_CONCEAL_PARAM_NOT_SPECIFIED,
                AACDEC_CONCEAL_PARAM_NOT_SPECIFIED,
                AACDEC_CONCEAL_PARAM_NOT_SPECIFIED,
                static_cast<FIXP_DBL>(AACDEC_CONCEAL_PARAM_NOT_SPECIFIED)),
            AAC_DEC_SET_PARAM_FAIL);
  EXPECT_EQ(CConcealment_SetParams_for_test(
                &params, AACDEC_CONCEAL_PARAM_NOT_SPECIFIED, -1,
                AACDEC_CONCEAL_PARAM_NOT_SPECIFIED,
                AACDEC_CONCEAL_PARAM_NOT_SPECIFIED,
                static_cast<FIXP_DBL>(AACDEC_CONCEAL_PARAM_NOT_SPECIFIED)),
            AAC_DEC_SET_PARAM_FAIL);
  EXPECT_EQ(CConcealment_SetParams_for_test(
                nullptr, AACDEC_CONCEAL_PARAM_NOT_SPECIFIED, 1,
                AACDEC_CONCEAL_PARAM_NOT_SPECIFIED,
                AACDEC_CONCEAL_PARAM_NOT_SPECIFIED,
                static_cast<FIXP_DBL>(AACDEC_CONCEAL_PARAM_NOT_SPECIFIED)),
            AAC_DEC_INVALID_HANDLE);
  EXPECT_EQ(CConcealment_SetParams_for_test(
                &params, AACDEC_CONCEAL_PARAM_NOT_SPECIFIED,
                AACDEC_CONCEAL_PARAM_NOT_SPECIFIED,
                CONCEAL_MAX_NUM_FADE_FACTORS,
                AACDEC_CONCEAL_PARAM_NOT_SPECIFIED,
                static_cast<FIXP_DBL>(AACDEC_CONCEAL_PARAM_NOT_SPECIFIED)),
            AAC_DEC_SET_PARAM_FAIL);
  EXPECT_EQ(CConcealment_SetParams_for_test(
                &params, AACDEC_CONCEAL_PARAM_NOT_SPECIFIED,
                AACDEC_CONCEAL_PARAM_NOT_SPECIFIED,
                AACDEC_CONCEAL_PARAM_NOT_SPECIFIED,
                CONCEAL_MAX_NUM_FADE_FACTORS << 1,
                static_cast<FIXP_DBL>(AACDEC_CONCEAL_PARAM_NOT_SPECIFIED)),
            AAC_DEC_SET_PARAM_FAIL);
  EXPECT_EQ(CConcealment_SetParams_for_test(
                &params, AACDEC_CONCEAL_PARAM_NOT_SPECIFIED,
                AACDEC_CONCEAL_PARAM_NOT_SPECIFIED,
                AACDEC_CONCEAL_PARAM_NOT_SPECIFIED,
                AACDEC_CONCEAL_PARAM_NOT_SPECIFIED, static_cast<FIXP_DBL>(-1)),
            AAC_DEC_SET_PARAM_FAIL);
}

TEST(ConcealParamsTest, SetAttenuationValidatesVectorsBeforeWriting) {
  CConcealParams params = MakeParams();
  std::array<SHORT, CONCEAL_MAX_NUM_FADE_FACTORS> fadeOut = {};
  std::array<SHORT, CONCEAL_MAX_NUM_FADE_FACTORS> fadeIn = {};
  fadeOut.fill(1);
  fadeIn.fill(2);

  EXPECT_EQ(CConcealment_SetAttenuation_for_test(nullptr, nullptr, nullptr),
            AAC_DEC_SET_PARAM_FAIL);
  EXPECT_EQ(CConcealment_SetAttenuation_for_test(nullptr, fadeOut.data(),
                                                 nullptr),
            AAC_DEC_INVALID_HANDLE);

  fadeOut[3] = -1;
  EXPECT_EQ(CConcealment_SetAttenuation_for_test(&params, fadeOut.data(),
                                                 nullptr),
            AAC_DEC_SET_PARAM_FAIL);
  fadeOut[3] = 1;
  fadeIn[2] = CONCEAL_MAX_QUANT_FACTOR + 1;
  EXPECT_EQ(CConcealment_SetAttenuation_for_test(&params, nullptr,
                                                 fadeIn.data()),
            AAC_DEC_SET_PARAM_FAIL);

  fadeIn[2] = 2;
  EXPECT_EQ(CConcealment_SetAttenuation_for_test(&params, fadeOut.data(),
                                                 fadeIn.data()),
            AAC_DEC_OK);
  EXPECT_NE(params.fadeOutFactor[0], 0);
  EXPECT_NE(params.fadeInFactor[0], 0);
}

TEST(ConcealStoreTest, StoreCopiesSpectralStateForMuteAndLpdMemory) {
  CConcealParams params = MakeParams(ConcealMethodMute);
  CConcealmentInfo info = MakeInfo(params);
  SpectrumChannel holder;
  holder.channel.icsInfo.WindowSequence = BLOCK_START;
  holder.channel.icsInfo.WindowShape = 1;
  holder.channel.specScale[0] = 6;
  holder.spectrum[0] = static_cast<FIXP_DBL>(1234);

  CConcealment_Store_for_test(&info, &holder.channel, &holder.staticInfo);

  EXPECT_EQ(info.windowSequence, BLOCK_START);
  EXPECT_EQ(info.windowShape, 1);
  EXPECT_EQ(info.specScale[0], 6);
  EXPECT_EQ(info.spectralCoefficient[0], static_cast<FIXP_CNCL>(1234));

  holder.channel.renderMode = AACDEC_RENDER_LPD;
  holder.channel.data.usac.mod[NB_DIV - 1] = 0;
  holder.staticInfo.lpc4_lsf[0] = static_cast<FIXP_LPC>(17);
  holder.staticInfo.last_tcx_gain = static_cast<FIXP_DBL>(77);
  holder.staticInfo.last_tcx_gain_e = 3;

  CConcealment_Store_for_test(&info, &holder.channel, &holder.staticInfo);

  EXPECT_EQ(info.lsf4[0], static_cast<FIXP_LPC>(17));
  EXPECT_EQ(info.last_tcx_gain, static_cast<FIXP_DBL>(77));
  EXPECT_EQ(info.last_tcx_gain_e, 3);
}

TEST(ConcealStoreTest, StoreSwapsSpectralAndWindowStateForInterpolation) {
  CConcealParams params = MakeParams(ConcealMethodInter);
  CConcealmentInfo info = MakeInfo(params);
  SpectrumChannel holder;
  info.windowSequence = BLOCK_LONG;
  info.windowShape = 0;
  info.specScale[0] = 2;
  info.spectralCoefficient[0] = static_cast<FIXP_CNCL>(11);
  holder.channel.icsInfo.WindowSequence = BLOCK_STOP;
  holder.channel.icsInfo.WindowShape = 1;
  holder.channel.specScale[0] = 7;
  holder.spectrum[0] = static_cast<FIXP_DBL>(99);

  CConcealment_Store_for_test(&info, &holder.channel, &holder.staticInfo);

  EXPECT_EQ(holder.channel.icsInfo.WindowSequence, BLOCK_LONG);
  EXPECT_EQ(holder.channel.icsInfo.WindowShape, 0);
  EXPECT_EQ(holder.channel.specScale[0], 2);
  EXPECT_EQ(holder.spectrum[0], static_cast<FIXP_DBL>(11));
  EXPECT_EQ(info.windowSequence, BLOCK_STOP);
  EXPECT_EQ(info.windowShape, 1);
  EXPECT_EQ(info.specScale[0], 7);
  EXPECT_EQ(info.spectralCoefficient[0], static_cast<FIXP_CNCL>(99));
}

TEST(ConcealStaticHelpersTest, WindowSequenceAndRandomSignHandleBoundaries) {
  EXPECT_EQ(CConcealment_GetWinSeq(BLOCK_START), BLOCK_STOP);
  EXPECT_EQ(CConcealment_GetWinSeq(BLOCK_SHORT), BLOCK_STOP);
  EXPECT_EQ(CConcealment_GetWinSeq(BLOCK_LONG), BLOCK_LONG);
  EXPECT_EQ(CConcealment_GetWinSeq(BLOCK_STOP), BLOCK_LONG);

  std::array<FIXP_DBL, 40> spectrum = {};
  spectrum.fill(static_cast<FIXP_DBL>(FL2FXCONST_DBL(0.25f)));
  CConcealment_ApplyRandomSign(15, spectrum.data(),
                               static_cast<int>(spectrum.size()));

  EXPECT_TRUE(std::any_of(spectrum.begin(), spectrum.end(),
                          [](FIXP_DBL value) { return value < 0; }));
  EXPECT_TRUE(std::any_of(spectrum.begin(), spectrum.end(),
                          [](FIXP_DBL value) { return value > 0; }));
}

TEST(ConcealStaticHelpersTest, BandEnergyAndInterpolationHandleBlockShapes) {
  SamplingTables tables;
  std::array<FIXP_DBL, 64> spectrum = {};
  for (size_t i = 0; i < spectrum.size(); ++i) {
    spectrum[i] = static_cast<FIXP_DBL>((i + 1) << 20);
  }
  std::array<int, 8> energy = {};

  CConcealment_CalcBandEnergy(spectrum.data(), &tables.info, BLOCK_LONG,
                              CConcealment_NoExpand, energy.data());
  EXPECT_GT(energy[0], 0);
  CConcealment_CalcBandEnergy(spectrum.data(), &tables.info, BLOCK_LONG,
                              CConcealment_Compress, energy.data());
  EXPECT_GT(energy[0], 0);
  CConcealment_CalcBandEnergy(spectrum.data(), &tables.info, BLOCK_SHORT,
                              CConcealment_NoExpand, energy.data());
  EXPECT_GT(energy[0], 0);
  CConcealment_CalcBandEnergy(spectrum.data(), &tables.info, BLOCK_SHORT,
                              CConcealment_Expand, energy.data());
  EXPECT_GT(energy[0], 0);

  SHORT specScalePrev = 1;
  SHORT specScaleAct = 3;
  SHORT specScaleOut = 0;
  std::array<int, 4> enPrev = {4, 5, 6, 7};
  std::array<int, 4> enAct = {7, 6, 5, 4};
  const FIXP_DBL before = spectrum[0];

  CConcealment_InterpolateBuffer(spectrum.data(), &specScalePrev,
                                 &specScaleAct, &specScaleOut, enPrev.data(),
                                 enAct.data(), 4, tables.longOffsets.data());

  EXPECT_EQ(specScaleOut, 3);
  EXPECT_NE(spectrum[0], before);
}

TEST(ConcealStaticHelpersTest, EquiFadeFrameTracksDirectionAndBounds) {
  CConcealParams params = MakeParams();
  params.numFadeInFrames = 2;

  EXPECT_EQ(findEquiFadeFrame(&params, -1, 0), 0);
  EXPECT_EQ(findEquiFadeFrame(&params, -1, 1), 0);
  EXPECT_LT(findEquiFadeFrame(&params, 5, 0), params.numFadeInFrames);
  EXPECT_GT(findEquiFadeFrame(&params, 0, 1), 0);
}

TEST(ConcealStateTest, NoiseMethodWalksLostMuteAndFadeInStates) {
  CConcealParams params = MakeParams(ConcealMethodNoise);
  params.numFadeOutFrames = 2;
  params.numFadeInFrames = 2;
  params.numMuteReleaseFrames = 0;
  CConcealmentInfo info = MakeInfo(params);
  SpectrumChannel holder;

  CConcealment_UpdateState(&info, 0, &holder.staticInfo, 1024,
                           &holder.channel);
  EXPECT_EQ(info.concealState, ConcealState_Single);

  CConcealment_UpdateState(&info, 0, &holder.staticInfo, 1024,
                           &holder.channel);
  EXPECT_EQ(info.concealState, ConcealState_FadeOut);

  CConcealment_UpdateState(&info, 0, &holder.staticInfo, 1024,
                           &holder.channel);
  EXPECT_EQ(info.concealState, ConcealState_Mute);

  CConcealment_UpdateState(&info, 1, &holder.staticInfo, 1024,
                           &holder.channel);
  EXPECT_EQ(info.concealState, ConcealState_FadeIn);

  CConcealment_UpdateState(&info, 1, &holder.staticInfo, 1024,
                           &holder.channel);
  CConcealment_UpdateState(&info, 1, &holder.staticInfo, 1024,
                           &holder.channel);
  EXPECT_EQ(info.concealState, ConcealState_Ok);
}

TEST(ConcealStateTest, InterMethodUsesPreviousFrameHistoryForTransitions) {
  CConcealParams params = MakeParams(ConcealMethodInter);
  params.numFadeOutFrames = 2;
  params.numFadeInFrames = 2;
  params.numMuteReleaseFrames = 0;
  CConcealmentInfo info = MakeInfo(params);
  SpectrumChannel holder;
  info.prevFrameOk[0] = 0;
  info.prevFrameOk[1] = 0;

  CConcealment_UpdateState(&info, 0, &holder.staticInfo, 1024,
                           &holder.channel);
  EXPECT_EQ(info.concealState, ConcealState_FadeOut);

  CConcealment_UpdateState(&info, 0, &holder.staticInfo, 1024,
                           &holder.channel);
  CConcealment_UpdateState(&info, 0, &holder.staticInfo, 1024,
                           &holder.channel);
  EXPECT_EQ(info.concealState, ConcealState_Mute);

  info.prevFrameOk[0] = 1;
  info.prevFrameOk[1] = 1;
  CConcealment_UpdateState(&info, 1, &holder.staticInfo, 1024,
                           &holder.channel);
  EXPECT_EQ(info.concealState, ConcealState_FadeIn);

  info.concealState = ConcealState_Single;
  CConcealment_UpdateState(&info, 1, &holder.staticInfo, 1024,
                           &holder.channel);
  EXPECT_EQ(info.concealState, ConcealState_Ok);
}

TEST(ConcealApplyNoiseTest, AppliesMuteFadeAndFadeInStateOutputs) {
  CConcealParams params = MakeParams(ConcealMethodNoise);
  params.numFadeOutFrames = 1;
  CConcealmentInfo info = MakeInfo(params);
  SpectrumChannel holder;
  SamplingTables tables;
  info.windowShape = 1;
  info.windowSequence = BLOCK_SHORT;
  info.concealState = ConcealState_Mute;
  holder.spectrum.fill(static_cast<FIXP_DBL>(123));

  EXPECT_EQ(CConcealment_ApplyNoise(&info, &holder.channel, &holder.staticInfo,
                                    &tables.info, 1024, 0),
            1);
  EXPECT_EQ(holder.channel.icsInfo.Valid, 0);
  EXPECT_EQ(holder.channel.icsInfo.WindowSequence, BLOCK_STOP);
  EXPECT_EQ(holder.spectrum[0], 0);

  holder.spectrum.fill(static_cast<FIXP_DBL>(321));
  info.concealState = ConcealState_FadeIn;
  EXPECT_EQ(CConcealment_ApplyNoise(&info, &holder.channel, &holder.staticInfo,
                                    &tables.info, 1024, 0),
            1);

  info.concealState = ConcealState_Single;
  info.cntFadeFrames = 0;
  info.windowSequence = BLOCK_LONG;
  std::fill(std::begin(info.spectralCoefficient),
            std::end(info.spectralCoefficient), static_cast<FIXP_CNCL>(55));
  EXPECT_EQ(CConcealment_ApplyNoise(&info, &holder.channel, &holder.staticInfo,
                                    &tables.info, 1024, 0),
            1);
  EXPECT_NE(holder.spectrum[0], 0);
}

TEST(ConcealFadeOutTest, HandlesShortAndLpdWindowLayouts) {
  CConcealParams params = MakeParams(ConcealMethodNoise);
  params.numFadeOutFrames = 1;
  CConcealmentInfo info = MakeInfo(params);
  SpectrumChannel holder;
  std::fill(std::begin(info.spectralCoefficient),
            std::end(info.spectralCoefficient), static_cast<FIXP_CNCL>(91));
  std::fill(std::begin(info.specScale), std::end(info.specScale),
            static_cast<SHORT>(4));
  info.windowSequence = BLOCK_SHORT;
  info.lastWinGrpLen = 1;

  EXPECT_EQ(CConcealment_ApplyFadeOut(1, &info, &holder.staticInfo, 1024,
                                      &holder.channel),
            1);
  EXPECT_EQ(holder.channel.specScale[0], 4);
  EXPECT_NE(holder.spectrum[0], 0);

  holder.spectrum.fill(0);
  info.lastRenderMode = AACDEC_RENDER_LPD;
  holder.staticInfo.last_lpd_mode = 1;
  info.cntFadeFrames = 2;
  EXPECT_EQ(CConcealment_ApplyFadeOut(1, &info, &holder.staticInfo, 1024,
                                      &holder.channel),
            1);
  EXPECT_EQ(info.spectralCoefficient[3 * (1024 >> 2)], 0);

  holder.staticInfo.last_lpd_mode = 2;
  EXPECT_EQ(CConcealment_ApplyFadeOut(0, &info, &holder.staticInfo, 1024,
                                      &holder.channel),
            1);
  holder.staticInfo.last_lpd_mode = 3;
  EXPECT_EQ(CConcealment_ApplyFadeOut(0, &info, &holder.staticInfo, 1024,
                                      &holder.channel),
            1);
}

TEST(ConcealTDFadingTest, AppliesFadingModesAndUpdatesHistory) {
  CConcealParams params = MakeParams(ConcealMethodInter);
  CConcealmentInfo info = MakeInfo(params);
  CAacDecoderStaticChannelInfo staticInfo = {};
  staticInfo.concealmentInfo = info;
  CAacDecoderStaticChannelInfo* staticInfoPtr = &staticInfo;
  std::array<PCM_DEC, 64> pcm = {};
  pcm.fill(static_cast<PCM_DEC>(FL2FXCONST_DBL(0.5f)));

  staticInfo.concealmentInfo.concealState = ConcealState_FadeOut;
  staticInfo.concealmentInfo.cntFadeFrames = 0;
  EXPECT_EQ(CConcealment_TDFading_for_test(64, &staticInfoPtr, 0, pcm.data(),
                                           nullptr),
            1);
  EXPECT_EQ(staticInfo.concealmentInfo.concealState_old,
            ConcealState_FadeOut);
  EXPECT_EQ(staticInfo.concealmentInfo.lastFadingType, FADE_TIMEDOMAIN);

  params.numFadeOutFrames = 0;
  staticInfo.concealmentInfo.concealState = ConcealState_Mute;
  EXPECT_EQ(CConcealment_TDFading_for_test(64, &staticInfoPtr, 0, pcm.data(),
                                           nullptr),
            1);
  EXPECT_EQ(staticInfo.concealmentInfo.fade_old, 0);
  EXPECT_EQ(staticInfo.concealmentInfo.lastFadingType,
            FADE_TIMEDOMAIN_TOSPECTRALMUTE);

  params.numFadeInFrames = 0;
  staticInfo.concealmentInfo.concealState_old = ConcealState_Mute;
  staticInfo.concealmentInfo.concealState = ConcealState_Ok;
  EXPECT_EQ(CConcealment_TDFading_for_test(64, &staticInfoPtr, 0, pcm.data(),
                                           nullptr),
            1);
  EXPECT_EQ(staticInfo.concealmentInfo.fade_old,
            static_cast<FIXP_DBL>(MAXVAL_DBL));
  EXPECT_EQ(staticInfo.concealmentInfo.lastFadingType,
            FADE_TIMEDOMAIN_FROMSPECTRALMUTE);
}

TEST(ConcealTDNoiseTest, RandomNoiseMutatesSeedAndActivePcm) {
  CConcealParams params = MakeParams(ConcealMethodNoise);
  params.comfortNoiseLevel = static_cast<FIXP_DBL>(MAXVAL_DBL);
  CConcealmentInfo info = MakeInfo(params);
  std::array<PCM_DEC, 8> pcm = {};

  CConcealment_TDNoise_Apply(&info, 1, 0, pcm.data());
  EXPECT_TRUE(std::all_of(pcm.begin(), pcm.end(),
                          [](PCM_DEC value) { return value == 0; }));

  info.concealState = ConcealState_FadeOut;
  const ULONG seedBefore = info.TDNoiseSeed;
  CConcealment_TDNoise_Apply(&info, 1, 0, pcm.data());
  EXPECT_NE(info.TDNoiseSeed, seedBefore);
  EXPECT_TRUE(std::any_of(pcm.begin(), pcm.end(),
                          [](PCM_DEC value) { return value != 0; }));
}

}  // namespace
