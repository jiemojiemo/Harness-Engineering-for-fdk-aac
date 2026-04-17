#include <array>

#include <gtest/gtest.h>

#define lppTransposer lppTransposer_for_test
#define lppTransposerHBE lppTransposerHBE_for_test
#define createLppTransposer createLppTransposer_for_test
#define resetLppTransposer resetLppTransposer_for_test
#include "../../libSBRdec/src/lpp_tran.cpp"
#undef lppTransposer
#undef lppTransposerHBE
#undef createLppTransposer
#undef resetLppTransposer

namespace {

FIXP_DBL SmoothBandwidth(FIXP_DBL value, FIXP_DBL previous) {
  FIXP_DBL accu;
  if (value < previous) {
    accu = fMultDiv2(FL2FXCONST_DBL(0.75f), value) +
           fMultDiv2(FL2FXCONST_DBL(0.25f), previous);
  } else {
    accu = fMultDiv2(FL2FXCONST_DBL(0.90625f), value) +
           fMultDiv2(FL2FXCONST_DBL(0.09375f), previous);
  }

  if (accu < (FL2FXCONST_DBL(0.015625f) >> 1)) {
    return FL2FXCONST_DBL(0.0f);
  }
  return fixMin(accu << 1, FL2FXCONST_DBL(0.99609375f));
}

}  // namespace

TEST(LppTranMapInvfModeTest, SelectsWhiteningFactorForModeTransitions) {
  const WHITENING_FACTORS factors = {
      FL2FXCONST_DBL(0.0f), FL2FXCONST_DBL(0.125f),
      FL2FXCONST_DBL(0.25f), FL2FXCONST_DBL(0.5f),
      FL2FXCONST_DBL(0.75f)};

  EXPECT_EQ(mapInvfMode(INVF_LOW_LEVEL, INVF_OFF, factors),
            factors.transitionLevel);
  EXPECT_EQ(mapInvfMode(INVF_LOW_LEVEL, INVF_LOW_LEVEL, factors),
            factors.lowLevel);
  EXPECT_EQ(mapInvfMode(INVF_MID_LEVEL, INVF_OFF, factors), factors.midLevel);
  EXPECT_EQ(mapInvfMode(INVF_HIGH_LEVEL, INVF_OFF, factors),
            factors.highLevel);
  EXPECT_EQ(mapInvfMode(INVF_OFF, INVF_LOW_LEVEL, factors),
            factors.transitionLevel);
  EXPECT_EQ(mapInvfMode(INVF_OFF, INVF_MID_LEVEL, factors), factors.off);
}

TEST(LppTranInverseFilteringLevelEmphasisTest,
     SmoothsBandwidthVectorAndZerosTinyValues) {
  TRANSPOSER_SETTINGS settings = {};
  SBR_LPP_TRANS transposer = {};
  std::array<INVF_MODE, 3> modes = {INVF_OFF, INVF_HIGH_LEVEL, INVF_OFF};
  std::array<INVF_MODE, 3> previousModes = {INVF_LOW_LEVEL, INVF_OFF, INVF_OFF};
  std::array<FIXP_DBL, 3> bandwidth = {};
  settings.whFactors.off = FL2FXCONST_DBL(0.0f);
  settings.whFactors.transitionLevel = FL2FXCONST_DBL(0.125f);
  settings.whFactors.lowLevel = FL2FXCONST_DBL(0.25f);
  settings.whFactors.midLevel = FL2FXCONST_DBL(0.5f);
  settings.whFactors.highLevel = FL2FXCONST_DBL(0.75f);
  transposer.pSettings = &settings;
  transposer.bwVectorOld[0] = FL2FXCONST_DBL(0.5f);
  transposer.bwVectorOld[1] = FL2FXCONST_DBL(0.0f);
  transposer.bwVectorOld[2] = FL2FXCONST_DBL(0.01f);

  inverseFilteringLevelEmphasis(&transposer, bandwidth.size(), modes.data(),
                                previousModes.data(), bandwidth.data());

  EXPECT_EQ(bandwidth[0],
            SmoothBandwidth(settings.whFactors.transitionLevel,
                            transposer.bwVectorOld[0]));
  EXPECT_EQ(bandwidth[1],
            SmoothBandwidth(settings.whFactors.highLevel,
                            transposer.bwVectorOld[1]));
  EXPECT_EQ(bandwidth[2], FL2FXCONST_DBL(0.0f));
}

TEST(CreateLppTransposerTest, RejectsUnsupportedTimeSlotCounts) {
  SBR_LPP_TRANS transposer = {};
  TRANSPOSER_SETTINGS settings = {};
  std::array<UCHAR, 2> master = {5, 10};
  std::array<UCHAR, 2> noise = {5, 10};

  const SBR_ERROR result = createLppTransposer_for_test(
      &transposer, &settings, 5, master.data(), 1, 10, 12, 32, noise.data(), 1,
      44100, 0, 2);

  EXPECT_EQ(result, SBRDEC_UNSUPPORTED_CONFIG);
  EXPECT_EQ(transposer.pSettings, &settings);
  EXPECT_EQ(settings.nCols, 32);
  EXPECT_EQ(settings.overlap, 2);
}

TEST(CreateLppTransposerTest, InitializesSecondaryChannelWithoutResettingSharedTables) {
  SBR_LPP_TRANS transposer = {};
  TRANSPOSER_SETTINGS settings = {};
  std::array<UCHAR, 2> master = {3, 4};
  std::array<UCHAR, 2> noise = {3, 4};

  const SBR_ERROR result = createLppTransposer_for_test(
      &transposer, &settings, 3, master.data(), 1, 4, 16, 64, noise.data(), 1,
      44100, 1, 4);

  EXPECT_EQ(result, SBRDEC_OK);
  EXPECT_EQ(transposer.pSettings, &settings);
  EXPECT_EQ(settings.nCols, 64);
  EXPECT_EQ(settings.overlap, 4);
  EXPECT_EQ(settings.noOfPatches, 0);
}

TEST(ResetLppTransposerTest, BuildsPatchTableBordersAndWhiteningFactors) {
  SBR_LPP_TRANS transposer = {};
  TRANSPOSER_SETTINGS settings = {};
  std::array<UCHAR, 5> master = {10, 14, 18, 22, 30};
  std::array<UCHAR, 3> noise = {10, 18, 30};
  settings.nCols = 32;
  transposer.pSettings = &settings;

  const SBR_ERROR result =
      resetLppTransposer_for_test(&transposer, 12, master.data(), 4,
                                  noise.data(), 2, 30, 44100);

  ASSERT_EQ(result, SBRDEC_OK);
  ASSERT_GE(settings.noOfPatches, 1);
  ASSERT_LE(settings.noOfPatches, MAX_NUM_PATCHES);
  EXPECT_EQ(settings.patchParam[0].targetStartBand, 12);
  EXPECT_GT(settings.patchParam[0].numBandsInPatch, 0);
  EXPECT_LT(settings.lbStartPatching, settings.lbStopPatching);
  EXPECT_EQ(settings.bwBorders[0], 18);
  EXPECT_EQ(settings.bwBorders[1], 30);
  EXPECT_EQ(settings.bwBorders[2], 255);
  EXPECT_GT(settings.whFactors.highLevel, settings.whFactors.off);
}

TEST(ResetLppTransposerTest, RejectsTooLowFourToOneStartBand) {
  SBR_LPP_TRANS transposer = {};
  TRANSPOSER_SETTINGS settings = {};
  std::array<UCHAR, 2> master = {3, 8};
  std::array<UCHAR, 2> noise = {3, 8};
  settings.nCols = 64;
  transposer.pSettings = &settings;

  EXPECT_EQ(resetLppTransposer_for_test(&transposer, 3, master.data(), 1,
                                        noise.data(), 1, 8, 44100),
            SBRDEC_UNSUPPORTED_CONFIG);
}

TEST(ResetLppTransposerTest, RejectsTooLowDualRateSourceBand) {
  SBR_LPP_TRANS transposer = {};
  TRANSPOSER_SETTINGS settings = {};
  std::array<UCHAR, 2> master = {4, 8};
  std::array<UCHAR, 2> noise = {4, 8};
  settings.nCols = 32;
  transposer.pSettings = &settings;

  EXPECT_EQ(resetLppTransposer_for_test(&transposer, 4, master.data(), 1,
                                        noise.data(), 1, 8, 44100),
            SBRDEC_UNSUPPORTED_CONFIG);
}
