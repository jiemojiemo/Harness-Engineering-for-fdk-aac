#include <algorithm>
#include <array>
#include <initializer_list>

#include <gtest/gtest.h>

#include "ms_stereo.h"
#include "psy_const.h"

namespace {

struct MsStereoHarness {
  PSY_DATA leftData = {};
  PSY_DATA rightData = {};
  PSY_OUT_CHANNEL leftOut = {};
  PSY_OUT_CHANNEL rightOut = {};
  std::array<FIXP_DBL, 4> leftSpectrum = {16, 12, 8, 4};
  std::array<FIXP_DBL, 4> rightSpectrum = {4, 2, -4, -2};
  std::array<FIXP_DBL, MAX_GROUPED_SFB> leftEnergyLd = {};
  std::array<FIXP_DBL, MAX_GROUPED_SFB> rightEnergyLd = {};
  std::array<FIXP_DBL, MAX_GROUPED_SFB> leftThresholdLd = {};
  std::array<FIXP_DBL, MAX_GROUPED_SFB> rightThresholdLd = {};
  std::array<INT, MAX_GROUPED_SFB + 1> sfbOffset = {};
  std::array<INT, MAX_GROUPED_SFB> msMask = {};
  INT msDigest = -1;

  MsStereoHarness() {
    leftData.mdctSpectrum = leftSpectrum.data();
    rightData.mdctSpectrum = rightSpectrum.data();
    leftOut.sfbEnergyLdData = leftEnergyLd.data();
    rightOut.sfbEnergyLdData = rightEnergyLd.data();
    leftOut.sfbThresholdLdData = leftThresholdLd.data();
    rightOut.sfbThresholdLdData = rightThresholdLd.data();
  }

  void SetBandOffsets(std::initializer_list<INT> offsets) {
    std::copy(offsets.begin(), offsets.end(), sfbOffset.begin());
  }

  void PreferMsForBand(INT band) {
    leftThresholdLd[band] = rightThresholdLd[band] = 1000;
    leftEnergyLd[band] = rightEnergyLd[band] = 10000;
    leftData.sfbEnergyMSLdData[band] = 500;
    rightData.sfbEnergyMSLdData[band] = 500;
    FillSharedBandData(band);
  }

  void PreferLrForBand(INT band) {
    leftThresholdLd[band] = rightThresholdLd[band] = 1000;
    leftEnergyLd[band] = rightEnergyLd[band] = 1000;
    leftData.sfbEnergyMSLdData[band] = 10000;
    rightData.sfbEnergyMSLdData[band] = 10000;
    FillSharedBandData(band);
  }

  void Process(const INT *isBook, INT allowMs, INT sfbCnt, INT sfbPerGroup,
               INT maxSfbPerGroup) {
    PSY_DATA *psyData[2] = {&leftData, &rightData};
    PSY_OUT_CHANNEL *psyOut[2] = {&leftOut, &rightOut};

    FDKaacEnc_MsStereoProcessing(psyData, psyOut, isBook, &msDigest,
                                 msMask.data(), allowMs, sfbCnt, sfbPerGroup,
                                 maxSfbPerGroup, sfbOffset.data());
  }

 private:
  void FillSharedBandData(INT band) {
    leftData.sfbThreshold.Long[band] = 70 + band;
    rightData.sfbThreshold.Long[band] = 50 + band;
    leftData.sfbEnergy.Long[band] = 700 + band;
    rightData.sfbEnergy.Long[band] = 500 + band;
    leftData.sfbEnergyMS.Long[band] = 300 + band;
    rightData.sfbEnergyMS.Long[band] = 200 + band;
    leftData.sfbSpreadEnergy.Long[band] = 80 + band;
    rightData.sfbSpreadEnergy.Long[band] = 40 + band;
  }
};

}  // namespace

TEST(FDKaacEncMsStereoProcessingTest,
     AppliesMsAndMarksAllWhenEveryBandPrefersMidSide) {
  MsStereoHarness h;
  h.SetBandOffsets({0, 2});
  h.PreferMsForBand(0);

  h.Process(nullptr, 1, 1, 1, 1);

  EXPECT_EQ(h.msDigest, SI_MS_MASK_ALL);
  EXPECT_EQ(h.msMask[0], 1);
  EXPECT_EQ(h.leftSpectrum[0], 10);
  EXPECT_EQ(h.rightSpectrum[0], 6);
  EXPECT_EQ(h.leftSpectrum[1], 7);
  EXPECT_EQ(h.rightSpectrum[1], 5);
  EXPECT_EQ(h.leftData.sfbThreshold.Long[0], 50);
  EXPECT_EQ(h.rightData.sfbThreshold.Long[0], 50);
  EXPECT_EQ(h.leftData.sfbEnergy.Long[0], 300);
  EXPECT_EQ(h.rightData.sfbEnergy.Long[0], 200);
  EXPECT_EQ(h.leftData.sfbSpreadEnergy.Long[0], 20);
  EXPECT_EQ(h.rightData.sfbSpreadEnergy.Long[0], 20);
}

TEST(FDKaacEncMsStereoProcessingTest, KeepsLeftRightCodingWhenMsIsDisallowed) {
  MsStereoHarness h;
  h.SetBandOffsets({0, 2});
  h.PreferMsForBand(0);

  h.Process(nullptr, 0, 1, 1, 1);

  EXPECT_EQ(h.msDigest, SI_MS_MASK_NONE);
  EXPECT_EQ(h.msMask[0], 0);
  EXPECT_EQ(h.leftSpectrum[0], 16);
  EXPECT_EQ(h.rightSpectrum[0], 4);
  EXPECT_EQ(h.leftSpectrum[1], 12);
  EXPECT_EQ(h.rightSpectrum[1], 2);
}

TEST(FDKaacEncMsStereoProcessingTest, UpgradesSparseMaskToAllWithinGroup) {
  MsStereoHarness h;
  h.SetBandOffsets({0, 1, 2});
  h.PreferMsForBand(0);
  h.PreferLrForBand(1);

  h.Process(nullptr, 1, 2, 2, 2);

  EXPECT_EQ(h.msDigest, SI_MS_MASK_ALL);
  EXPECT_EQ(h.msMask[0], 1);
  EXPECT_EQ(h.msMask[1], 1);
  EXPECT_EQ(h.leftSpectrum[0], 10);
  EXPECT_EQ(h.rightSpectrum[0], 6);
  EXPECT_EQ(h.leftSpectrum[1], 7);
  EXPECT_EQ(h.rightSpectrum[1], 5);
}

TEST(FDKaacEncMsStereoProcessingTest,
     KeepsSomeDigestWhenFalseBandIsAFullSingleBandGroup) {
  MsStereoHarness h;
  h.SetBandOffsets({0, 1, 2});
  h.PreferMsForBand(0);
  h.PreferLrForBand(1);

  h.Process(nullptr, 1, 2, 1, 1);

  EXPECT_EQ(h.msDigest, SI_MS_MASK_SOME);
  EXPECT_EQ(h.msMask[0], 1);
  EXPECT_EQ(h.msMask[1], 0);
  EXPECT_EQ(h.leftSpectrum[0], 10);
  EXPECT_EQ(h.rightSpectrum[0], 6);
  EXPECT_EQ(h.leftSpectrum[1], 12);
  EXPECT_EQ(h.rightSpectrum[1], 2);
}

TEST(FDKaacEncMsStereoProcessingTest, PreservesIntensityMaskAsSome) {
  MsStereoHarness h;
  h.SetBandOffsets({0, 1, 2});
  h.PreferMsForBand(0);
  h.PreferMsForBand(1);
  std::array<INT, 2> isBook = {1, 1};
  h.msMask[0] = 1;
  h.msMask[1] = 0;

  h.Process(isBook.data(), 1, 2, 1, 1);

  EXPECT_EQ(h.msDigest, SI_MS_MASK_SOME);
  EXPECT_EQ(h.msMask[0], 1);
  EXPECT_EQ(h.msMask[1], 0);
  EXPECT_EQ(h.leftSpectrum[0], 16);
  EXPECT_EQ(h.rightSpectrum[0], 4);
}
