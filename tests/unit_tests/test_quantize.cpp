#include <array>

#include <gtest/gtest.h>

#include "quantize.h"

TEST(FDKaacEncQuantizeSpectrumTest, QuantizesPositiveNegativeAndZeroLines) {
  const std::array<INT, 3> sfbOffset = {0, 3, 4};
  const std::array<FIXP_DBL, 4> mdctSpectrum = {
      FL2FXCONST_DBL(0.5f), FL2FXCONST_DBL(-0.5f), 0,
      FL2FXCONST_DBL(0.25f)};
  const std::array<INT, 2> scalefactors = {0, 4};
  std::array<SHORT, 4> quantizedSpectrum = {};

  FDKaacEnc_QuantizeSpectrum(2, 1, 1, sfbOffset.data(), mdctSpectrum.data(), 0,
                             scalefactors.data(), quantizedSpectrum.data(), 0);

  EXPECT_GT(quantizedSpectrum[0], 0);
  EXPECT_LT(quantizedSpectrum[1], 0);
  EXPECT_EQ(quantizedSpectrum[2], 0);
  EXPECT_GT(quantizedSpectrum[3], 0);
}

TEST(FDKaacEncQuantizeSpectrumTest, UsesDeadZoneQuantizerForSignedLines) {
  const std::array<INT, 2> sfbOffset = {0, 3};
  const std::array<FIXP_DBL, 3> mdctSpectrum = {
      FL2FXCONST_DBL(0.5f), FL2FXCONST_DBL(-0.5f), 0};
  const std::array<INT, 1> scalefactors = {4};
  std::array<SHORT, 3> quantizedSpectrum = {};

  FDKaacEnc_QuantizeSpectrum(1, 1, 1, sfbOffset.data(), mdctSpectrum.data(), 0,
                             scalefactors.data(), quantizedSpectrum.data(), 1);

  EXPECT_GT(quantizedSpectrum[0], 0);
  EXPECT_LT(quantizedSpectrum[1], 0);
  EXPECT_EQ(quantizedSpectrum[2], 0);
}

TEST(FDKaacEncCalcSfbDistTest, QuantizesSignedLinesBeforeCalculatingDistortion) {
  const std::array<FIXP_DBL, 3> mdctSpectrum = {
      FL2FXCONST_DBL(0.5f), FL2FXCONST_DBL(-0.5f), 0};
  std::array<SHORT, 3> quantSpectrum = {};

  FIXP_DBL distortion = FDKaacEnc_calcSfbDist(
      mdctSpectrum.data(), quantSpectrum.data(), mdctSpectrum.size(), 0, 0);

  EXPECT_NE(distortion, (FIXP_DBL)0);
  EXPECT_GT(quantSpectrum[0], 0);
  EXPECT_LT(quantSpectrum[1], 0);
  EXPECT_EQ(quantSpectrum[2], 0);
}

TEST(FDKaacEncCalcSfbQuantEnergyAndDistTest,
     CalculatesEnergyAndDistortionForSignedQuantizedLines) {
  std::array<FIXP_DBL, 3> mdctSpectrum = {
      FL2FXCONST_DBL(0.5f), FL2FXCONST_DBL(-0.5f), 0};
  std::array<SHORT, 3> quantSpectrum = {-2, 0, 2};
  FIXP_DBL energy = 0;
  FIXP_DBL distortion = 0;

  FDKaacEnc_calcSfbQuantEnergyAndDist(
      mdctSpectrum.data(), quantSpectrum.data(), quantSpectrum.size(), 0, &energy,
      &distortion);

  EXPECT_NE(energy, (FIXP_DBL)0);
  EXPECT_NE(distortion, (FIXP_DBL)0);
}

TEST(FDKaacEncCalcSfbQuantEnergyAndDistTest,
     UsesRightShiftPathForSignedQuantizedLinesWithNegativeGain) {
  std::array<FIXP_DBL, 2> mdctSpectrum = {FL2FXCONST_DBL(0.25f),
                                          FL2FXCONST_DBL(-0.25f)};
  std::array<SHORT, 2> quantSpectrum = {2, -2};
  FIXP_DBL energy = 0;
  FIXP_DBL distortion = 0;

  FDKaacEnc_calcSfbQuantEnergyAndDist(
      mdctSpectrum.data(), quantSpectrum.data(), quantSpectrum.size(), -16,
      &energy, &distortion);

  EXPECT_NE(energy, (FIXP_DBL)0);
  EXPECT_NE(distortion, (FIXP_DBL)0);
}

TEST(FDKaacEncCalcSfbQuantEnergyAndDistTest,
     ClearsEnergyAndDistortionForOutOfRangeQuantizedLine) {
  std::array<FIXP_DBL, 1> mdctSpectrum = {FL2FXCONST_DBL(0.25f)};
  std::array<SHORT, 1> quantSpectrum = {MAX_QUANT + 1};
  FIXP_DBL energy = 123;
  FIXP_DBL distortion = 456;

  FDKaacEnc_calcSfbQuantEnergyAndDist(
      mdctSpectrum.data(), quantSpectrum.data(), quantSpectrum.size(), 0, &energy,
      &distortion);

  EXPECT_EQ(energy, (FIXP_DBL)0);
  EXPECT_EQ(distortion, (FIXP_DBL)0);
}
