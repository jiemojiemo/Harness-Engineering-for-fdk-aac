#include <array>

#include <gtest/gtest.h>

#include "grp_data.h"
#include "psy_const.h"

namespace {

constexpr INT kGranuleLength = 1024;
constexpr INT kGranuleLengthShort = kGranuleLength / TRANS_FAC;

TEST(FDKaacEncGroupShortDataTest,
     RegroupsOffsetsAndAccumulatesBandDataAcrossGroups) {
  std::array<FIXP_DBL, kGranuleLength> spectrum = {};
  for (INT wnd = 0; wnd < TRANS_FAC; ++wnd) {
    for (INT line = 0; line < kGranuleLengthShort; ++line) {
      spectrum[wnd * kGranuleLengthShort + line] = wnd * 1000 + line + 1;
    }
  }
  const auto originalSpectrum = spectrum;

  SFB_THRESHOLD threshold = {};
  SFB_ENERGY energy = {};
  SFB_ENERGY energyMs = {};
  SFB_ENERGY spreadEnergy = {};
  for (INT wnd = 0; wnd < TRANS_FAC; ++wnd) {
    threshold.Short[wnd][0] = 10 + wnd;
    threshold.Short[wnd][1] = 20 + wnd;
    energy.Short[wnd][0] = 30 + wnd;
    energy.Short[wnd][1] = 40 + wnd;
    energyMs.Short[wnd][0] = 50 + wnd;
    energyMs.Short[wnd][1] = 60 + wnd;
    spreadEnergy.Short[wnd][0] = 70 + wnd;
    spreadEnergy.Short[wnd][1] = 80 + wnd;
  }

  constexpr INT sfbCnt = 3;
  constexpr INT sfbActive = 2;
  const INT sfbOffset[sfbCnt + 1] = {0, 3, 5, kGranuleLengthShort};
  const FIXP_DBL sfbMinSnrLdData[sfbCnt] = {101, 202, 303};
  std::array<INT, MAX_GROUPED_SFB + 1> groupedSfbOffset = {};
  std::array<FIXP_DBL, MAX_GROUPED_SFB> groupedSfbMinSnrLdData = {};
  INT maxSfbPerGroup = -1;

  constexpr INT noOfGroups = 2;
  const INT groupLen[noOfGroups] = {3, 5};

  FDKaacEnc_groupShortData(
      spectrum.data(), &threshold, &energy, &energyMs, &spreadEnergy, sfbCnt,
      sfbActive, sfbOffset, sfbMinSnrLdData, groupedSfbOffset.data(),
      &maxSfbPerGroup, groupedSfbMinSnrLdData.data(), noOfGroups, groupLen,
      kGranuleLength);

  EXPECT_EQ(maxSfbPerGroup, 2);
  EXPECT_EQ(groupedSfbOffset[0], 0);
  EXPECT_EQ(groupedSfbOffset[1], 9);
  EXPECT_EQ(groupedSfbOffset[2], 15);
  EXPECT_EQ(groupedSfbOffset[3], 384);
  EXPECT_EQ(groupedSfbOffset[4], 399);
  EXPECT_EQ(groupedSfbOffset[5], 409);
  EXPECT_EQ(groupedSfbOffset[6], kGranuleLength);
  EXPECT_EQ(groupedSfbMinSnrLdData[0], sfbMinSnrLdData[0]);
  EXPECT_EQ(groupedSfbMinSnrLdData[1], sfbMinSnrLdData[1]);
  EXPECT_EQ(groupedSfbMinSnrLdData[3], sfbMinSnrLdData[0]);
  EXPECT_EQ(groupedSfbMinSnrLdData[4], sfbMinSnrLdData[1]);

  EXPECT_EQ(threshold.Long[0], 33);
  EXPECT_EQ(threshold.Long[1], 63);
  EXPECT_EQ(threshold.Long[3], 75);
  EXPECT_EQ(threshold.Long[4], 125);
  EXPECT_EQ(energy.Long[0], 93);
  EXPECT_EQ(energy.Long[1], 123);
  EXPECT_EQ(energy.Long[3], 175);
  EXPECT_EQ(energy.Long[4], 225);
  EXPECT_EQ(energyMs.Long[0], 153);
  EXPECT_EQ(energyMs.Long[1], 183);
  EXPECT_EQ(energyMs.Long[3], 275);
  EXPECT_EQ(energyMs.Long[4], 325);
  EXPECT_EQ(spreadEnergy.Long[0], 213);
  EXPECT_EQ(spreadEnergy.Long[1], 243);
  EXPECT_EQ(spreadEnergy.Long[3], 375);
  EXPECT_EQ(spreadEnergy.Long[4], 425);

  EXPECT_EQ(spectrum[0], originalSpectrum[0]);
  EXPECT_EQ(spectrum[3], originalSpectrum[kGranuleLengthShort + 0]);
  EXPECT_EQ(spectrum[9], originalSpectrum[3]);
  EXPECT_EQ(spectrum[13], originalSpectrum[2 * kGranuleLengthShort + 3]);
  EXPECT_EQ(spectrum[384], originalSpectrum[3 * kGranuleLengthShort + 0]);
  EXPECT_EQ(spectrum[389], originalSpectrum[4 * kGranuleLengthShort + 2]);
  EXPECT_EQ(spectrum[399], originalSpectrum[3 * kGranuleLengthShort + 3]);
  EXPECT_EQ(spectrum[408], originalSpectrum[7 * kGranuleLengthShort + 4]);
}

TEST(FDKaacEncGroupShortDataTest,
     SaturatesSummedBandsAndKeepsMaxSfbAtOneForZeroSpectrum) {
  std::array<FIXP_DBL, kGranuleLength> spectrum = {};
  SFB_THRESHOLD threshold = {};
  SFB_ENERGY energy = {};
  SFB_ENERGY energyMs = {};
  SFB_ENERGY spreadEnergy = {};
  for (INT wnd = 0; wnd < TRANS_FAC; ++wnd) {
    threshold.Short[wnd][0] = (FIXP_DBL)MAXVAL_DBL;
    energy.Short[wnd][0] = (FIXP_DBL)MAXVAL_DBL;
    energyMs.Short[wnd][0] = (FIXP_DBL)MAXVAL_DBL;
    spreadEnergy.Short[wnd][0] = (FIXP_DBL)MAXVAL_DBL;
  }

  constexpr INT sfbCnt = 2;
  constexpr INT sfbActive = 1;
  const INT sfbOffset[sfbCnt + 1] = {0, 2, kGranuleLengthShort};
  const FIXP_DBL sfbMinSnrLdData[sfbCnt] = {77, 0};
  std::array<INT, MAX_GROUPED_SFB + 1> groupedSfbOffset = {};
  std::array<FIXP_DBL, MAX_GROUPED_SFB> groupedSfbMinSnrLdData = {};
  INT maxSfbPerGroup = -1;

  const INT groupLen[1] = {TRANS_FAC};

  FDKaacEnc_groupShortData(
      spectrum.data(), &threshold, &energy, &energyMs, &spreadEnergy, sfbCnt,
      sfbActive, sfbOffset, sfbMinSnrLdData, groupedSfbOffset.data(),
      &maxSfbPerGroup, groupedSfbMinSnrLdData.data(), 1, groupLen,
      kGranuleLength);

  EXPECT_EQ(maxSfbPerGroup, 1);
  EXPECT_EQ(groupedSfbOffset[0], 0);
  EXPECT_EQ(groupedSfbOffset[1], 16);
  EXPECT_EQ(groupedSfbOffset[2], kGranuleLength);
  EXPECT_EQ(groupedSfbMinSnrLdData[0], sfbMinSnrLdData[0]);
  EXPECT_EQ(threshold.Long[0], (FIXP_DBL)MAXVAL_DBL);
  EXPECT_EQ(energy.Long[0], (FIXP_DBL)MAXVAL_DBL);
  EXPECT_EQ(energyMs.Long[0], (FIXP_DBL)MAXVAL_DBL);
  EXPECT_EQ(spreadEnergy.Long[0], (FIXP_DBL)MAXVAL_DBL);
}

}  // namespace
