#include <array>

#include <gtest/gtest.h>

#include "adj_thr.h"

void FDKaacEnc_bitresCalcBitFac(const INT bitresBits, const INT maxBitresBits,
                                const INT pe, const INT lastWindowSequence,
                                const INT avgBits, const FIXP_DBL maxBitFac,
                                const ADJ_THR_STATE* AdjThr,
                                ATS_ELEMENT* adjThrChan,
                                FIXP_DBL* pBitresFac,
                                INT* pBitresFac_e);

namespace {

CHANNEL_MAPPING MakeChannelMapping(INT nElements) {
  CHANNEL_MAPPING mapping = {};
  mapping.nElements = nElements;
  return mapping;
}

struct ElementHarness {
  QC_OUT_CHANNEL qcOutChannel[2] = {};
  QC_OUT_ELEMENT qcElement = {};
  PSY_OUT_CHANNEL psyOutChannel[2] = {};
  PSY_OUT_ELEMENT psyOutElement = {};

  explicit ElementHarness(INT nChannels) {
    for (INT ch = 0; ch < nChannels; ++ch) {
      qcElement.qcOutChannel[ch] = &qcOutChannel[ch];

      psyOutChannel[ch].sfbCnt = 1;
      psyOutChannel[ch].sfbPerGroup = 1;
      psyOutChannel[ch].maxSfbPerGroup = 1;
      psyOutChannel[ch].lastWindowSequence = LONG_WINDOW;
      psyOutChannel[ch].sfbThresholdLdData = qcOutChannel[ch].sfbThresholdLdData;
      psyOutChannel[ch].sfbMinSnrLdData = qcOutChannel[ch].sfbMinSnrLdData;
      psyOutChannel[ch].sfbEnergyLdData = qcOutChannel[ch].sfbEnergyLdData;
      psyOutElement.psyOutChannel[ch] = &psyOutChannel[ch];
    }
  }
};

TEST(AdjThrLifecycleTest, AllocatesElementsAndCloseClearsHandle) {
  ADJ_THR_STATE* handle = nullptr;

  ASSERT_EQ(FDKaacEnc_AdjThrNew(&handle, 2), 0);
  ASSERT_NE(handle, nullptr);
  EXPECT_NE(handle->adjThrStateElem[0], nullptr);
  EXPECT_NE(handle->adjThrStateElem[1], nullptr);

  FDKaacEnc_AdjThrClose(&handle);

  EXPECT_EQ(handle, nullptr);
}

TEST(AdjThrLifecycleTest, CloseHandlesNullState) {
  ADJ_THR_STATE* handle = nullptr;

  FDKaacEnc_AdjThrClose(&handle);

  EXPECT_EQ(handle, nullptr);
}

TEST(AdjThrInitTest, ConfiguresLowDelayAndHighBitrateParameters) {
  ADJ_THR_STATE state = {};
  ATS_ELEMENT element0 = {};
  ATS_ELEMENT element1 = {};
  CHANNEL_MAPPING mapping = MakeChannelMapping(2);

  mapping.elInfo[0].elType = ID_SCE;
  mapping.elInfo[0].nChannelsInEl = 1;
  mapping.elInfo[0].relativeBits = FL2FXCONST_DBL(0.5f);
  mapping.elInfo[1].elType = ID_CPE;
  mapping.elInfo[1].nChannelsInEl = 2;
  mapping.elInfo[1].relativeBits = FL2FXCONST_DBL(0.5f);

  state.adjThrStateElem[0] = &element0;
  state.adjThrStateElem[1] = &element1;

  FDKaacEnc_AdjThrInit(&state, 1000, 0, &mapping, 48000, 128000, 1,
                       AACENC_BR_MODE_FULL, 0, 1, FL2FXCONST_DBL(0.25f));

  EXPECT_EQ(state.bitDistributionMode, AACENC_BD_MODE_INTRA_ELEMENT);
  EXPECT_EQ(state.maxIter2ndGuess, 3);
  EXPECT_EQ(element0.peMin, fMultI(FL2FXCONST_DBL(0.8f), 1000));
  EXPECT_EQ(element0.peMax, fMultI(FL2FXCONST_DBL(0.6f), 1000) << 1);
  EXPECT_EQ(element0.peOffset, 0);
  EXPECT_TRUE(element0.ahParam.modifyMinSnr);
  EXPECT_EQ(element0.ahParam.startSfbL, 15);
  EXPECT_EQ(element0.ahParam.startSfbS, 3);
  EXPECT_EQ(element0.dynBitsLast, -1);
  EXPECT_EQ(element0.peLast, 0);
  EXPECT_EQ(element0.vbrQualFactor, FL2FXCONST_DBL(0.25f));
  EXPECT_NE(element0.bits2PeFactor_m, 0);
  EXPECT_EQ(element1.peOffset, 0);
}

TEST(AdjThrInitTest, ConfiguresLowBitrateNonLowDelayParameters) {
  ADJ_THR_STATE state = {};
  ATS_ELEMENT element = {};
  CHANNEL_MAPPING mapping = MakeChannelMapping(1);

  mapping.elInfo[0].elType = ID_SCE;
  mapping.elInfo[0].nChannelsInEl = 1;
  mapping.elInfo[0].relativeBits = static_cast<FIXP_DBL>(MAXVAL_DBL);

  state.adjThrStateElem[0] = &element;

  FDKaacEnc_AdjThrInit(&state, 1000, 0, &mapping, 16000, 16000, 0,
                       AACENC_BR_MODE_REDUCED, 0, 0, FL2FXCONST_DBL(0.4f));

  EXPECT_EQ(state.bitDistributionMode, AACENC_BD_MODE_INTER_ELEMENT);
  EXPECT_EQ(state.maxIter2ndGuess, 1);
  EXPECT_EQ(element.peMin, fMultI(FL2FXCONST_DBL(0.8f), 1000) >> 1);
  EXPECT_EQ(element.peMax, fMultI(FL2FXCONST_DBL(0.6f), 1000));
  EXPECT_GT(element.peOffset, 0);
  EXPECT_FALSE(element.ahParam.modifyMinSnr);
  EXPECT_EQ(element.ahParam.startSfbL, 0);
  EXPECT_EQ(element.ahParam.startSfbS, 0);
}

TEST(AdjThrBitresTest, UpdatesBitresFactorForLongWindow) {
  ADJ_THR_STATE state = {};
  ATS_ELEMENT element = {};
  CHANNEL_MAPPING mapping = MakeChannelMapping(1);
  FIXP_DBL factor = 0;
  INT factorExp = 0;

  mapping.elInfo[0].elType = ID_SCE;
  mapping.elInfo[0].nChannelsInEl = 1;
  mapping.elInfo[0].relativeBits = static_cast<FIXP_DBL>(MAXVAL_DBL);
  state.adjThrStateElem[0] = &element;

  FDKaacEnc_AdjThrInit(&state, 1000, 0, &mapping, 48000, 64000, 0,
                       AACENC_BR_MODE_FULL, 0, 0, FL2FXCONST_DBL(0.3f));

  const INT oldPeMin = element.peMin;
  const INT oldPeMax = element.peMax;

  FDKaacEnc_bitresCalcBitFac(200, 400, 900, LONG_WINDOW, 256,
                             FL2FXCONST_DBL(2.0f), &state, &element, &factor,
                             &factorExp);

  EXPECT_GT(factor, 0);
  EXPECT_GE(factorExp, 0);
  EXPECT_NE(element.peMin, oldPeMin);
  EXPECT_NE(element.peMax, oldPeMax);
}

TEST(AdjThrDistributeBitsTest, HandlesZeroDynamicBitsForReducedBitres) {
  ADJ_THR_STATE state = {};
  ATS_ELEMENT element = {};
  CHANNEL_MAPPING mapping = MakeChannelMapping(1);
  PSY_OUT_CHANNEL psyChannel = {};
  PSY_OUT_CHANNEL* psyChannels[2] = {&psyChannel, nullptr};
  PE_DATA peData = {};
  INT grantedPe = -1;
  INT grantedPeCorr = -1;

  mapping.elInfo[0].elType = ID_SCE;
  mapping.elInfo[0].nChannelsInEl = 1;
  mapping.elInfo[0].relativeBits = static_cast<FIXP_DBL>(MAXVAL_DBL);
  state.adjThrStateElem[0] = &element;
  FDKaacEnc_AdjThrInit(&state, 1000, 0, &mapping, 16000, 16000, 0,
                       AACENC_BR_MODE_REDUCED, 0, 0, FL2FXCONST_DBL(0.3f));

  element.peCorrectionFactor_m = FL2FXCONST_DBL(0.5f);
  element.peCorrectionFactor_e = 1;
  element.dynBitsLast = 0;
  psyChannel.lastWindowSequence = LONG_WINDOW;
  peData.pe = 200;

  FDKaacEnc_DistributeBits(&state, &element, psyChannels, &peData, &grantedPe,
                           &grantedPeCorr, 1, 0, 0, 64, 128,
                           FL2FXCONST_DBL(2.0f), AACENC_BR_MODE_REDUCED);

  EXPECT_EQ(grantedPe, 0);
  EXPECT_EQ(grantedPeCorr, 0);
  EXPECT_EQ(element.peLast, 0);
  EXPECT_EQ(element.dynBitsLast, -1);
  EXPECT_EQ(element.peCorrectionFactor_e, 1);
}

TEST(AdjThrDistributeBitsTest, ComputesPositivePeForFullBitresAndShortWindow) {
  ADJ_THR_STATE state = {};
  ATS_ELEMENT element = {};
  CHANNEL_MAPPING mapping = MakeChannelMapping(1);
  PSY_OUT_CHANNEL psyChannel = {};
  PSY_OUT_CHANNEL* psyChannels[2] = {&psyChannel, nullptr};
  PE_DATA peData = {};
  INT grantedPe = 0;
  INT grantedPeCorr = 0;

  mapping.elInfo[0].elType = ID_SCE;
  mapping.elInfo[0].nChannelsInEl = 1;
  mapping.elInfo[0].relativeBits = static_cast<FIXP_DBL>(MAXVAL_DBL);
  state.adjThrStateElem[0] = &element;
  FDKaacEnc_AdjThrInit(&state, 1000, 0, &mapping, 48000, 64000, 0,
                       AACENC_BR_MODE_FULL, 0, 0, FL2FXCONST_DBL(0.3f));

  element.peLast = 600;
  element.dynBitsLast = 120;
  psyChannel.lastWindowSequence = SHORT_WINDOW;
  peData.pe = 1200;

  FDKaacEnc_DistributeBits(&state, &element, psyChannels, &peData, &grantedPe,
                           &grantedPeCorr, 1, 0, 300, 128, 512,
                           FL2FXCONST_DBL(2.0f), AACENC_BR_MODE_FULL);

  EXPECT_GT(grantedPe, 0);
  EXPECT_GT(grantedPeCorr, 0);
  EXPECT_EQ(element.peLast, grantedPe);
  EXPECT_EQ(element.dynBitsLast, -1);
}

TEST(AdjThrAdjustThresholdsTest, WeightsThresholdsForIntraElementCbrMode) {
  ADJ_THR_STATE state = {};
  ATS_ELEMENT element = {};
  CHANNEL_MAPPING mapping = MakeChannelMapping(1);
  ElementHarness harness(1);
  QC_OUT qcOut = {};
  QC_OUT_ELEMENT* qcElements[8] = {};
  const PSY_OUT_ELEMENT* psyElements[8] = {};

  mapping.elInfo[0].elType = ID_SCE;
  mapping.elInfo[0].nChannelsInEl = 1;
  state.bitDistributionMode = AACENC_BD_MODE_INTRA_ELEMENT;
  state.adjThrStateElem[0] = &element;

  harness.qcElement.grantedPeCorr = 100;
  harness.qcElement.peData.pe = 100;
  harness.qcOutChannel[0].sfbThresholdLdData[0] = 11;
  harness.qcOutChannel[0].sfbEnFacLd[0] = 5;

  qcElements[0] = &harness.qcElement;
  psyElements[0] = &harness.psyOutElement;

  FDKaacEnc_AdjustThresholds(&state, qcElements, &qcOut, psyElements, 1,
                             &mapping);

  EXPECT_EQ(harness.qcOutChannel[0].sfbThresholdLdData[0], 16);
}

TEST(AdjThrAdjustThresholdsTest,
     WeightsThresholdsForInterElementCbrModeWithoutGlobalReduction) {
  ADJ_THR_STATE state = {};
  ATS_ELEMENT element = {};
  CHANNEL_MAPPING mapping = MakeChannelMapping(1);
  ElementHarness harness(1);
  QC_OUT qcOut = {};
  QC_OUT_ELEMENT* qcElements[8] = {};
  const PSY_OUT_ELEMENT* psyElements[8] = {};

  mapping.elInfo[0].elType = ID_SCE;
  mapping.elInfo[0].nChannelsInEl = 1;
  mapping.elInfo[0].relativeBits = static_cast<FIXP_DBL>(MAXVAL_DBL);
  state.adjThrStateElem[0] = &element;
  FDKaacEnc_AdjThrInit(&state, 1000, 0, &mapping, 48000, 64000, 0,
                       AACENC_BR_MODE_FULL, 0, 0, FL2FXCONST_DBL(0.3f));

  harness.qcElement.staticBitsUsed = 0;
  harness.qcElement.extBitsUsed = 0;
  harness.qcElement.peData.pe = 0;
  harness.qcOutChannel[0].sfbThresholdLdData[0] = 20;
  harness.qcOutChannel[0].sfbEnFacLd[0] = 3;
  qcOut.totalGrantedPeCorr = 100;
  qcOut.totalNoRedPe = 100;

  qcElements[0] = &harness.qcElement;
  psyElements[0] = &harness.psyOutElement;

  FDKaacEnc_AdjustThresholds(&state, qcElements, &qcOut, psyElements, 1,
                             &mapping);

  EXPECT_EQ(harness.qcOutChannel[0].sfbThresholdLdData[0], 23);
}

TEST(AdjThrAdjustThresholdsTest, WeightsThresholdsInVbrModeForUnsupportedType) {
  ADJ_THR_STATE state = {};
  ATS_ELEMENT element = {};
  CHANNEL_MAPPING mapping = MakeChannelMapping(1);
  ElementHarness harness(1);
  QC_OUT qcOut = {};
  QC_OUT_ELEMENT* qcElements[8] = {};
  const PSY_OUT_ELEMENT* psyElements[8] = {};

  mapping.elInfo[0].elType = ID_DSE;
  mapping.elInfo[0].nChannelsInEl = 1;
  state.adjThrStateElem[0] = &element;

  harness.qcOutChannel[0].sfbThresholdLdData[0] = 30;
  harness.qcOutChannel[0].sfbEnFacLd[0] = 4;
  qcElements[0] = &harness.qcElement;
  psyElements[0] = &harness.psyOutElement;

  FDKaacEnc_AdjustThresholds(&state, qcElements, &qcOut, psyElements, 0,
                             &mapping);

  EXPECT_EQ(harness.qcOutChannel[0].sfbThresholdLdData[0], 34);
}

}  // namespace
