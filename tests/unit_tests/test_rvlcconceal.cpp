#include <algorithm>

#include <gtest/gtest.h>

#include "rvlcconceal.h"

namespace {

void AttachDynamicAndCommonData(CAacDecoderChannelInfo *channelInfo,
                                CAacDecoderDynamicData *dynamicData,
                                CAacDecoderCommonData *commonData) {
  channelInfo->pDynData = dynamicData;
  channelInfo->pComData = commonData;
}

struct RvlcConcealHarness {
  CAacDecoderChannelInfo channelInfo = {};
  CAacDecoderDynamicData dynamicData = {};
  CAacDecoderCommonData commonData = {};
  CAacDecoderStaticChannelInfo staticData = {};

  RvlcConcealHarness() {
    AttachDynamicAndCommonData(&channelInfo, &dynamicData, &commonData);
  }

  void ConfigureWindow(BLOCK_TYPE windowSequence, UCHAR numWindowGroups,
                       UCHAR maxSfbTransmitted) {
    channelInfo.icsInfo.WindowSequence = windowSequence;
    RvlcInfo().numWindowGroups = numWindowGroups;
    RvlcInfo().maxSfbTransmitted = maxSfbTransmitted;
  }

  void ResetScaleFactors(SHORT value) {
    std::fill(std::begin(dynamicData.aScaleFactor),
              std::end(dynamicData.aScaleFactor), value);
  }

  void SetBand(int group, int band, UCHAR codebook, SHORT forwardValue,
               SHORT backwardValue) {
    const int index = Index(group, band);
    dynamicData.aCodeBook[index] = codebook;
    commonData.overlay.aac.aRvlcScfFwd[index] = forwardValue;
    commonData.overlay.aac.aRvlcScfBwd[index] = backwardValue;
  }

  void SetPreviousBand(int group, int band, UCHAR codebook, SHORT scaleFactor) {
    const int index = Index(group, band);
    staticData.concealmentInfo.aRvlcPreviousCodebook[index] = codebook;
    staticData.concealmentInfo.aRvlcPreviousScaleFactor[index] = scaleFactor;
  }

  static int Index(int group, int band) { return 16 * group + band; }

  CErRvlcInfo &RvlcInfo() { return commonData.overlay.aac.erRvlcInfo; }
};

}  // namespace

TEST(RvlcConcealBidirectionalCurrentFrameTest,
     SingleBandUsesNearestReferenceValuesPerCodebookFamily) {
  RvlcConcealHarness harness;
  harness.ConfigureWindow(BLOCK_LONG, 1, 15);
  harness.dynamicData.RawDataInfo.GlobalGain = 150;
  harness.RvlcInfo().conceal_min = 7;
  harness.RvlcInfo().conceal_max = 7;
  harness.RvlcInfo().rev_global_gain = 140;
  harness.RvlcInfo().dpcm_is_last_position = 109;
  harness.RvlcInfo().dpcm_noise_last_position = 17;
  harness.RvlcInfo().dpcm_noise_nrg = 4;

  harness.SetBand(0, 0, 6, 44, 99);
  harness.SetBand(0, 1, NOISE_HCB, 16, 99);
  harness.SetBand(0, 2, NOISE_HCB, 22, 99);
  harness.SetBand(0, 3, INTENSITY_HCB2, 19, 99);
  harness.SetBand(0, 4, INTENSITY_HCB, 13, 99);
  harness.SetBand(0, 5, 5, 40, 99);
  harness.SetBand(0, 6, ZERO_HCB, 88, 99);
  harness.SetBand(0, 8, ZERO_HCB, 99, 88);
  harness.SetBand(0, 9, 7, 99, 35);
  harness.SetBand(0, 10, INTENSITY_HCB, 99, 9);
  harness.SetBand(0, 11, INTENSITY_HCB2, 99, 15);
  harness.SetBand(0, 12, NOISE_HCB, 99, 20);
  harness.SetBand(0, 13, NOISE_HCB, 99, 24);
  harness.SetBand(0, 14, 8, 99, 31);

  harness.ResetScaleFactors(-321);

  harness.dynamicData.aCodeBook[7] = INTENSITY_HCB;
  BidirectionalEstimation_UseLowerScfOfCurrentFrame(&harness.channelInfo);
  EXPECT_EQ(harness.dynamicData.aScaleFactor[7], 9);
  EXPECT_EQ(harness.dynamicData.aScaleFactor[0], 44);
  EXPECT_EQ(harness.dynamicData.aScaleFactor[14], 31);

  harness.dynamicData.aCodeBook[7] = NOISE_HCB;
  BidirectionalEstimation_UseLowerScfOfCurrentFrame(&harness.channelInfo);
  EXPECT_EQ(harness.dynamicData.aScaleFactor[7], 20);

  harness.dynamicData.aCodeBook[7] = 11;
  BidirectionalEstimation_UseLowerScfOfCurrentFrame(&harness.channelInfo);
  EXPECT_EQ(harness.dynamicData.aScaleFactor[7], 35);

  harness.dynamicData.aScaleFactor[7] = 123;
  harness.dynamicData.aCodeBook[7] = ZERO_HCB;
  BidirectionalEstimation_UseLowerScfOfCurrentFrame(&harness.channelInfo);
  EXPECT_EQ(harness.dynamicData.aScaleFactor[7], 123);
}

TEST(RvlcConcealBidirectionalCurrentFrameTest,
     RangeConcealmentHonorsInitBoundsAndCopiesOuterBands) {
  RvlcConcealHarness harness;
  harness.ConfigureWindow(BLOCK_SHORT, 2, 5);

  for (int band = 0; band < 5; ++band) {
    harness.SetBand(0, band, 5,
                    static_cast<SHORT>(10 + band),
                    static_cast<SHORT>(30 - band));
    harness.SetBand(1, band, 5,
                    static_cast<SHORT>(50 + band),
                    static_cast<SHORT>(40 + band));
  }

  harness.ResetScaleFactors(-1);
  harness.RvlcInfo().conceal_min = CONCEAL_MIN_INIT;
  harness.RvlcInfo().conceal_max = RvlcConcealHarness::Index(1, 3);
  BidirectionalEstimation_UseLowerScfOfCurrentFrame(&harness.channelInfo);
  EXPECT_EQ(harness.RvlcInfo().conceal_min, 0);
  EXPECT_EQ(harness.dynamicData.aScaleFactor[0], 10);
  EXPECT_EQ(harness.dynamicData.aScaleFactor[4], 14);
  EXPECT_EQ(harness.dynamicData.aScaleFactor[16], 40);
  EXPECT_EQ(harness.dynamicData.aScaleFactor[19], 43);
  EXPECT_EQ(harness.dynamicData.aScaleFactor[20], 44);

  for (int band = 0; band < 5; ++band) {
    harness.SetBand(0, band, 5,
                    static_cast<SHORT>(100 + band),
                    static_cast<SHORT>(80 - band));
    harness.SetBand(1, band, 5,
                    static_cast<SHORT>(130 + band),
                    static_cast<SHORT>(120 - band));
  }

  harness.ResetScaleFactors(-2);
  harness.RvlcInfo().conceal_min = 1;
  harness.RvlcInfo().conceal_max = CONCEAL_MAX_INIT;
  BidirectionalEstimation_UseLowerScfOfCurrentFrame(&harness.channelInfo);
  EXPECT_EQ(harness.RvlcInfo().conceal_max, RvlcConcealHarness::Index(1, 4));
  EXPECT_EQ(harness.dynamicData.aScaleFactor[0], 100);
  EXPECT_EQ(harness.dynamicData.aScaleFactor[1], 101);
  EXPECT_EQ(harness.dynamicData.aScaleFactor[18], 118);
  EXPECT_EQ(harness.dynamicData.aScaleFactor[20], 116);
}

TEST(RvlcConcealPreviousFrameReferenceTest,
     UsesPreviousScaleFactorsOnlyForMatchingCodebookFamilies) {
  RvlcConcealHarness harness;
  harness.ConfigureWindow(BLOCK_LONG, 1, 9);
  harness.RvlcInfo().conceal_min = 1;
  harness.RvlcInfo().conceal_max = 7;

  harness.SetBand(0, 0, 5, 99, 88);
  harness.SetBand(0, 1, ZERO_HCB, 77, 66);
  harness.SetBand(0, 2, INTENSITY_HCB, 12, 8);
  harness.SetBand(0, 3, INTENSITY_HCB2, 4, 9);
  harness.SetBand(0, 4, NOISE_HCB, 30, 20);
  harness.SetBand(0, 5, NOISE_HCB, 7, 9);
  harness.SetBand(0, 6, 6, 10, 11);
  harness.SetBand(0, 7, 7, 2, 5);
  harness.SetBand(0, 8, 6, 55, 44);

  harness.SetPreviousBand(0, 2, INTENSITY_HCB2, 6);
  harness.SetPreviousBand(0, 3, NOISE_HCB, 2);
  harness.SetPreviousBand(0, 4, NOISE_HCB, 15);
  harness.SetPreviousBand(0, 5, 4, 3);
  harness.SetPreviousBand(0, 6, 8, 3);
  harness.SetPreviousBand(0, 7, ZERO_HCB, 1);

  harness.ResetScaleFactors(-5);
  BidirectionalEstimation_UseScfOfPrevFrameAsReference(&harness.channelInfo,
                                                       &harness.staticData);

  EXPECT_EQ(harness.dynamicData.aScaleFactor[0], 99);
  EXPECT_EQ(harness.dynamicData.aScaleFactor[1], 0);
  EXPECT_EQ(harness.dynamicData.aScaleFactor[2], 6);
  EXPECT_EQ(harness.dynamicData.aScaleFactor[3], 4);
  EXPECT_EQ(harness.dynamicData.aScaleFactor[4], 15);
  EXPECT_EQ(harness.dynamicData.aScaleFactor[5], 7);
  EXPECT_EQ(harness.dynamicData.aScaleFactor[6], 3);
  EXPECT_EQ(harness.dynamicData.aScaleFactor[7], 5);
  EXPECT_EQ(harness.dynamicData.aScaleFactor[8], 44);
}

TEST(RvlcConcealStatisticalEstimationTest,
     SelectsForwardOrBackwardDirectionPerCodebookClass) {
  RvlcConcealHarness harness;
  harness.ConfigureWindow(BLOCK_LONG, 1, 6);

  harness.SetBand(0, 0, ZERO_HCB, 30, 40);
  harness.SetBand(0, 1, INTENSITY_HCB, 3, 5);
  harness.SetBand(0, 2, INTENSITY_HCB2, 4, 10);
  harness.SetBand(0, 3, NOISE_HCB, 20, 1);
  harness.SetBand(0, 4, 5, 2, 6);
  harness.SetBand(0, 5, 6, 3, 7);

  harness.ResetScaleFactors(-9);
  StatisticalEstimation(&harness.channelInfo);

  EXPECT_EQ(harness.dynamicData.aScaleFactor[0], -9);
  EXPECT_EQ(harness.dynamicData.aScaleFactor[1], 3);
  EXPECT_EQ(harness.dynamicData.aScaleFactor[2], 4);
  EXPECT_EQ(harness.dynamicData.aScaleFactor[3], 1);
  EXPECT_EQ(harness.dynamicData.aScaleFactor[4], 2);
  EXPECT_EQ(harness.dynamicData.aScaleFactor[5], 3);
}

TEST(RvlcConcealPredictiveInterpolationTest,
     FallsBackWhenPreviousFrameUsesDifferentCodebookFamily) {
  RvlcConcealHarness harness;
  harness.ConfigureWindow(BLOCK_LONG, 1, 7);

  harness.SetBand(0, 0, ZERO_HCB, 99, 88);
  harness.SetBand(0, 1, INTENSITY_HCB2, 12, 8);
  harness.SetBand(0, 2, INTENSITY_HCB, 6, 9);
  harness.SetBand(0, 3, NOISE_HCB, 25, 20);
  harness.SetBand(0, 4, NOISE_HCB, 7, 11);
  harness.SetBand(0, 5, 7, 5, 10);
  harness.SetBand(0, 6, 6, 4, 3);

  harness.SetPreviousBand(0, 1, INTENSITY_HCB, 6);
  harness.SetPreviousBand(0, 2, NOISE_HCB, 4);
  harness.SetPreviousBand(0, 3, NOISE_HCB, 18);
  harness.SetPreviousBand(0, 4, INTENSITY_HCB2, 3);
  harness.SetPreviousBand(0, 5, 8, 4);
  harness.SetPreviousBand(0, 6, ZERO_HCB, 2);

  harness.ResetScaleFactors(-3);
  PredictiveInterpolation(&harness.channelInfo, &harness.staticData);

  EXPECT_EQ(harness.dynamicData.aScaleFactor[0], 0);
  EXPECT_EQ(harness.dynamicData.aScaleFactor[1], 6);
  EXPECT_EQ(harness.dynamicData.aScaleFactor[2], -110);
  EXPECT_EQ(harness.dynamicData.aScaleFactor[3], 18);
  EXPECT_EQ(harness.dynamicData.aScaleFactor[4], -110);
  EXPECT_EQ(harness.dynamicData.aScaleFactor[5], 4);
  EXPECT_EQ(harness.dynamicData.aScaleFactor[6], 0);
}
