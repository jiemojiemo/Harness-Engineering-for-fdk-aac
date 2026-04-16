#include <array>

#include <gtest/gtest.h>

#include "band_nrg.h"

TEST(FDKaacEncCalcSfbMaxScaleSpecTest, TracksLargestMagnitudePerBand) {
  const std::array<FIXP_DBL, 4> spectrum = {0, 1 << 20, -(1 << 24), 1 << 10};
  const std::array<INT, 3> bandOffset = {0, 2, 4};
  std::array<INT, 2> maxScale = {};

  FDKaacEnc_CalcSfbMaxScaleSpec(spectrum.data(), bandOffset.data(),
                                maxScale.data(), maxScale.size());

  EXPECT_GT(maxScale[0], maxScale[1]);
  EXPECT_LE(maxScale[0], DFRACT_BITS - 2);
  EXPECT_LE(maxScale[1], DFRACT_BITS - 2);
}

TEST(FDKaacEncCheckBandEnergyOptimTest,
     ReturnsMaximumEnergyAndMarksSilentBands) {
  const std::array<FIXP_DBL, 4> spectrum = {1 << 22, -(1 << 21), 0, 0};
  const std::array<INT, 2> maxScale = {6, 3};
  const std::array<INT, 3> bandOffset = {0, 2, 4};
  std::array<FIXP_DBL, 2> bandEnergy = {};
  std::array<FIXP_DBL, 2> bandEnergyLd = {};

  const FIXP_DBL maxEnergy = FDKaacEnc_CheckBandEnergyOptim(
      spectrum.data(), maxScale.data(), bandOffset.data(), bandEnergy.size(),
      bandEnergy.data(), bandEnergyLd.data(), 1);

  EXPECT_GT(maxEnergy, (FIXP_DBL)0);
  EXPECT_GT(bandEnergy[0], (FIXP_DBL)0);
  EXPECT_EQ(bandEnergy[1], (FIXP_DBL)0);
  EXPECT_GT(bandEnergyLd[0], FL2FXCONST_DBL(-1.0f));
  EXPECT_EQ(bandEnergyLd[1], FL2FXCONST_DBL(-1.0f));
}

TEST(FDKaacEncCalcBandEnergyOptimLongTest, RescalesSilentLongBandsToZero) {
  const std::array<FIXP_DBL, 4> spectrum = {};
  std::array<INT, 2> maxScale = {6, 2};
  const std::array<INT, 3> bandOffset = {0, 2, 4};
  std::array<FIXP_DBL, 2> bandEnergy = {7, 9};
  std::array<FIXP_DBL, 2> bandEnergyLd = {};

  const INT shiftBits = FDKaacEnc_CalcBandEnergyOptimLong(
      spectrum.data(), maxScale.data(), bandOffset.data(), bandEnergy.size(),
      bandEnergy.data(), bandEnergyLd.data());

  EXPECT_EQ(shiftBits, 0);
  EXPECT_EQ(bandEnergy[0], (FIXP_DBL)0);
  EXPECT_EQ(bandEnergy[1], (FIXP_DBL)0);
  EXPECT_EQ(bandEnergyLd[0], FL2FXCONST_DBL(-1.0f));
  EXPECT_EQ(bandEnergyLd[1], FL2FXCONST_DBL(-1.0f));
}

TEST(FDKaacEncCalcBandEnergyOptimLongTest, ScalesActiveLongBands) {
  const std::array<FIXP_DBL, 4> spectrum = {1 << 24, 1 << 23, 1 << 22,
                                            -(1 << 21)};
  std::array<INT, 2> maxScale = {4, 2};
  const std::array<INT, 3> bandOffset = {0, 2, 4};
  std::array<FIXP_DBL, 2> bandEnergy = {};
  std::array<FIXP_DBL, 2> bandEnergyLd = {};

  const INT shiftBits = FDKaacEnc_CalcBandEnergyOptimLong(
      spectrum.data(), maxScale.data(), bandOffset.data(), bandEnergy.size(),
      bandEnergy.data(), bandEnergyLd.data());

  EXPECT_GE(shiftBits, 0);
  EXPECT_GT(bandEnergy[0], (FIXP_DBL)0);
  EXPECT_GT(bandEnergy[1], (FIXP_DBL)0);
  EXPECT_GT(bandEnergyLd[0], FL2FXCONST_DBL(-1.0f));
  EXPECT_GT(bandEnergyLd[1], FL2FXCONST_DBL(-1.0f));
}

TEST(FDKaacEncCalcBandEnergyOptimShortTest, ScalesShortBandEnergies) {
  const std::array<FIXP_DBL, 4> spectrum = {1 << 23, -(1 << 22), 1 << 20,
                                            -(1 << 19)};
  std::array<INT, 2> maxScale = {5, 2};
  const std::array<INT, 3> bandOffset = {0, 2, 4};
  std::array<FIXP_DBL, 2> bandEnergy = {};

  FDKaacEnc_CalcBandEnergyOptimShort(spectrum.data(), maxScale.data(),
                                     bandOffset.data(), bandEnergy.size(),
                                     bandEnergy.data());

  EXPECT_GT(bandEnergy[0], (FIXP_DBL)0);
  EXPECT_GT(bandEnergy[1], (FIXP_DBL)0);
  EXPECT_GT(bandEnergy[0], bandEnergy[1]);
}

TEST(FDKaacEncCalcBandNrgMSOptTest, ComputesMidSideEnergyWithoutLdData) {
  const std::array<FIXP_DBL, 4> left = {1 << 20, 1 << 19, 1 << 18, 1 << 17};
  const std::array<FIXP_DBL, 4> right = {1 << 19, -(1 << 18), 1 << 17,
                                         -(1 << 16)};
  std::array<INT, 2> leftScale = {6, 3};
  std::array<INT, 2> rightScale = {5, 2};
  const std::array<INT, 3> bandOffset = {0, 2, 4};
  std::array<FIXP_DBL, 2> midEnergy = {};
  std::array<FIXP_DBL, 2> sideEnergy = {};
  std::array<FIXP_DBL, 2> midLd = {11, 13};
  std::array<FIXP_DBL, 2> sideLd = {17, 19};

  FDKaacEnc_CalcBandNrgMSOpt(
      left.data(), right.data(), leftScale.data(), rightScale.data(),
      bandOffset.data(), midEnergy.size(), midEnergy.data(), sideEnergy.data(),
      0, midLd.data(), sideLd.data());

  EXPECT_GT(midEnergy[0], (FIXP_DBL)0);
  EXPECT_GT(sideEnergy[0], (FIXP_DBL)0);
  EXPECT_GT(midEnergy[1], (FIXP_DBL)0);
  EXPECT_GT(sideEnergy[1], (FIXP_DBL)0);
  EXPECT_EQ(midLd[0], 11);
  EXPECT_EQ(sideLd[1], 19);
}

TEST(FDKaacEncCalcBandNrgMSOptTest, ComputesMidSideLdDataWhenRequested) {
  const std::array<FIXP_DBL, 4> left = {1 << 23, 1 << 22, 0, 0};
  const std::array<FIXP_DBL, 4> right = {1 << 22, -(1 << 21), 0, 0};
  std::array<INT, 2> leftScale = {6, 4};
  std::array<INT, 2> rightScale = {5, 4};
  const std::array<INT, 3> bandOffset = {0, 2, 4};
  std::array<FIXP_DBL, 2> midEnergy = {};
  std::array<FIXP_DBL, 2> sideEnergy = {};
  std::array<FIXP_DBL, 2> midLd = {};
  std::array<FIXP_DBL, 2> sideLd = {};

  FDKaacEnc_CalcBandNrgMSOpt(
      left.data(), right.data(), leftScale.data(), rightScale.data(),
      bandOffset.data(), midEnergy.size(), midEnergy.data(), sideEnergy.data(),
      1, midLd.data(), sideLd.data());

  EXPECT_GT(midEnergy[0], (FIXP_DBL)0);
  EXPECT_GT(sideEnergy[0], (FIXP_DBL)0);
  EXPECT_EQ(midEnergy[1], (FIXP_DBL)0);
  EXPECT_EQ(sideEnergy[1], (FIXP_DBL)0);
  EXPECT_GT(midLd[0], FL2FXCONST_DBL(-1.0f));
  EXPECT_GT(sideLd[0], FL2FXCONST_DBL(-1.0f));
  EXPECT_EQ(midLd[1], FL2FXCONST_DBL(-1.0f));
  EXPECT_EQ(sideLd[1], FL2FXCONST_DBL(-1.0f));
}
