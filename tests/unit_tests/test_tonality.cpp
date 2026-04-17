#include <array>

#include <gtest/gtest.h>

#include "tonality.h"

TEST(FDKaacEncCalculateFullTonalityTest, LeavesTonalityUnchangedWhenPnsIsDisabled) {
  FIXP_DBL spectrum[4] = {FL2FXCONST_DBL(0.25f), FL2FXCONST_DBL(0.125f),
                          FL2FXCONST_DBL(0.0625f), FL2FXCONST_DBL(0.03125f)};
  INT maxScale[2] = {0, 0};
  FIXP_DBL energy[2] = {};
  FIXP_SGL tonality[2] = {123, 456};
  INT offsets[3] = {0, 2, 4};

  FDKaacEnc_CalculateFullTonality(spectrum, maxScale, energy, tonality, 2,
                                  offsets, 0);

  EXPECT_EQ(tonality[0], 123);
  EXPECT_EQ(tonality[1], 456);
}

TEST(FDKaacEncCalculateFullTonalityTest, MarksSilentBandsAsMaximumTonality) {
  FIXP_DBL spectrum[4] = {};
  INT maxScale[2] = {0, 6};
  FIXP_DBL energy[2] = {};
  FIXP_SGL tonality[2] = {};
  INT offsets[3] = {0, 2, 4};

  FDKaacEnc_CalculateFullTonality(spectrum, maxScale, energy, tonality, 2,
                                  offsets, 1);

  EXPECT_EQ(tonality[0], (FIXP_SGL)MAXVAL_SGL);
  EXPECT_EQ(tonality[1], (FIXP_SGL)MAXVAL_SGL);
}

TEST(FDKaacEncCalculateFullTonalityTest, LimitsNonSilentHighRatioBandsToZeroTonality) {
  FIXP_DBL spectrum[6] = {FL2FXCONST_DBL(0.5f), FL2FXCONST_DBL(0.25f),
                          FL2FXCONST_DBL(0.125f), FL2FXCONST_DBL(0.25f),
                          FL2FXCONST_DBL(0.5f), FL2FXCONST_DBL(0.125f)};
  INT maxScale[3] = {0, 6, 2};
  FIXP_DBL energy[3] = {FL2FXCONST_DBL(-1.0f), (FIXP_DBL)MAXVAL_DBL,
                        FL2FXCONST_DBL(0.0f)};
  FIXP_SGL tonality[3] = {};
  INT offsets[4] = {0, 2, 4, 6};

  FDKaacEnc_CalculateFullTonality(spectrum, maxScale, energy, tonality, 3,
                                  offsets, 1);

  EXPECT_EQ(tonality[0], (FIXP_SGL)0);
  EXPECT_EQ(tonality[1], (FIXP_SGL)0);
}

TEST(FDKaacEncCalculateFullTonalityTest, PreservesComputedTonalityForBandBelowRatioLimit) {
  FIXP_DBL spectrum[6] = {FL2FXCONST_DBL(0.5f), FL2FXCONST_DBL(0.25f),
                          FL2FXCONST_DBL(0.125f), FL2FXCONST_DBL(0.25f),
                          FL2FXCONST_DBL(0.5f), FL2FXCONST_DBL(0.125f)};
  INT maxScale[3] = {0, 6, 2};
  FIXP_DBL energy[3] = {FL2FXCONST_DBL(-1.0f), (FIXP_DBL)MAXVAL_DBL,
                        FL2FXCONST_DBL(0.0f)};
  FIXP_SGL tonality[3] = {};
  INT offsets[4] = {0, 2, 4, 6};

  FDKaacEnc_CalculateFullTonality(spectrum, maxScale, energy, tonality, 3,
                                  offsets, 1);

  EXPECT_EQ(tonality[2], (FIXP_SGL)18039);
}

TEST(FDKaacEncCalculateFullTonalityTest, SkipsTrailingSmoothingForOddLineCounts) {
  std::array<FIXP_DBL, 32> spectrum{};
  spectrum.fill(FL2FXCONST_DBL(0.25f));
  INT maxScale[1] = {0};
  FIXP_DBL energy[1] = {FL2FXCONST_DBL(0.0f)};
  FIXP_SGL tonality[1] = {};
  INT offsets[2] = {0, 9};

  FDKaacEnc_CalculateFullTonality(spectrum.data(), maxScale, energy, tonality,
                                  1, offsets, 1);

  EXPECT_EQ(tonality[0], (FIXP_SGL)610);
}

TEST(FDKaacEncCalculateFullTonalityTest,
     MarksNonSilentBandsAsMaximumTonalityBelowChaosThreshold) {
  std::array<FIXP_DBL, 32> spectrum{};
  spectrum.fill(FL2FXCONST_DBL(0.25f));
  INT maxScale[1] = {0};
  FIXP_DBL energy[1] = {FL2FXCONST_DBL(0.25f)};
  FIXP_SGL tonality[1] = {};
  INT offsets[2] = {0, 9};

  FDKaacEnc_CalculateFullTonality(spectrum.data(), maxScale, energy, tonality,
                                  1, offsets, 1);

  EXPECT_EQ(tonality[0], (FIXP_SGL)MAXVAL_SGL);
}
