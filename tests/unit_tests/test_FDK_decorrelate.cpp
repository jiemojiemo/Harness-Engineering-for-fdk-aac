#include <array>

#include <gtest/gtest.h>

#define DuckerCalcEnergy DuckerCalcEnergy_for_test
#define DuckerInit DuckerInit_for_test
#define FDKdecorrelateApply FDKdecorrelateApply_for_test
#define FDKdecorrelateClose FDKdecorrelateClose_for_test
#define FDKdecorrelateInit FDKdecorrelateInit_for_test
#define FDKdecorrelateOpen FDKdecorrelateOpen_for_test
#define getAddrDirectSignalMaxVal getAddrDirectSignalMaxVal_for_test
#include "FDK_decorrelate.h"
#include "../../libFDK/src/FDK_decorrelate.cpp"

#undef DuckerCalcEnergy
#undef DuckerInit
#undef FDKdecorrelateApply
#undef FDKdecorrelateClose
#undef FDKdecorrelateInit
#undef FDKdecorrelateOpen
#undef getAddrDirectSignalMaxVal

namespace {

constexpr int kDecorBufferLen = 2 * (825 + 373);

struct DecorHarness {
  DECORR_DEC decor = {};
  std::array<FIXP_DBL, kDecorBufferLen> buffer = {};

  void Open() {
    EXPECT_EQ(FDKdecorrelateOpen_for_test(&decor, buffer.data(),
                                          static_cast<INT>(buffer.size())),
              0);
  }
};

INT InitDecor(FDK_DECORR_TYPE type, INT nrHybBands, INT decorrConfig, INT seed,
              INT partiallyComplex, INT useFractDelay, INT isLegacyPS) {
  DecorHarness harness;
  if (FDKdecorrelateOpen_for_test(&harness.decor, harness.buffer.data(),
                                  static_cast<INT>(harness.buffer.size())) !=
      0) {
    return 1;
  }
  return FDKdecorrelateInit_for_test(&harness.decor, nrHybBands, type,
                                     DUCKER_AUTOMATIC, decorrConfig, seed,
                                     partiallyComplex, useFractDelay,
                                     isLegacyPS, 1);
}

}  // namespace

TEST(FDKdecorrelateOpenTest, RejectsTooSmallExternalBuffer) {
  DECORR_DEC decor = {};
  std::array<FIXP_DBL, 4> buffer = {};

  EXPECT_EQ(FDKdecorrelateOpen_for_test(&decor, buffer.data(),
                                        static_cast<INT>(buffer.size())),
            1);
}

TEST(FDKdecorrelateOpenTest, AssignsExternalBufferUntilClose) {
  DecorHarness harness;

  harness.Open();

  EXPECT_EQ(harness.decor.stateBufferCplx, harness.buffer.data());
  EXPECT_EQ(harness.decor.L_stateBufferCplx, 0);
  EXPECT_EQ(harness.decor.delayBufferCplx, nullptr);
  EXPECT_EQ(FDKdecorrelateClose_for_test(&harness.decor), 0);
  EXPECT_EQ(harness.decor.stateBufferCplx, nullptr);
  EXPECT_EQ(harness.decor.L_delayBufferCplx, 0);
  EXPECT_EQ(FDKdecorrelateClose_for_test(nullptr), 1);
}

TEST(FDKdecorrelateInitTest, ConfiguresParametricStereoModes) {
  DecorHarness harness;
  harness.Open();

  ASSERT_EQ(FDKdecorrelateInit_for_test(&harness.decor, 71, DECORR_PS,
                                        DUCKER_AUTOMATIC, 2, 7, 0, 0, 1, 1),
            0);
  EXPECT_EQ(harness.decor.L_stateBufferCplx, 720);
  EXPECT_EQ(harness.decor.L_delayBufferCplx, 514);
  EXPECT_EQ(harness.decor.ducker.duckerType, DUCKER_PS);
  EXPECT_EQ(harness.decor.ducker.parameterBands, 20);
  EXPECT_EQ(harness.decor.stateBufferOffset[0], 0);
  EXPECT_EQ(harness.decor.stateBufferOffset[1], 6);
  EXPECT_EQ(harness.decor.stateBufferOffset[2], 14);

  ASSERT_EQ(FDKdecorrelateInit_for_test(&harness.decor, 71, DECORR_PS,
                                        DUCKER_AUTOMATIC, 0, 0, 1, 0, 0, 1),
            0);
  EXPECT_EQ(harness.decor.L_stateBufferCplx, 336);
  EXPECT_EQ(harness.decor.L_delayBufferCplx, 1066);
  EXPECT_EQ(harness.decor.ducker.parameterBands, 28);
  EXPECT_EQ(harness.decor.partiallyComplex, 1);
}

TEST(FDKdecorrelateInitTest, ConfiguresUsacAndLowDelayModes) {
  DecorHarness harness;
  harness.Open();

  ASSERT_EQ(FDKdecorrelateInit_for_test(&harness.decor, 71, DECORR_USAC,
                                        DUCKER_AUTOMATIC, 0, 0, 0, 0, 0, 1),
            0);
  EXPECT_EQ(harness.decor.L_stateBufferCplx, 1018);
  EXPECT_EQ(harness.decor.L_delayBufferCplx, 1286);
  EXPECT_EQ(harness.decor.ducker.duckerType, DUCKER_MPS);
  EXPECT_EQ(harness.decor.ducker.parameterBands, 28);
  EXPECT_EQ(harness.decor.REV_filtType[0], COMMON_REAL);

  ASSERT_EQ(FDKdecorrelateInit_for_test(&harness.decor, 64, DECORR_LD,
                                        DUCKER_AUTOMATIC, 2, 3, 0, 0, 0, 1),
            0);
  EXPECT_EQ(harness.decor.L_stateBufferCplx, 1650);
  EXPECT_EQ(harness.decor.L_delayBufferCplx, 746);
  EXPECT_EQ(harness.decor.ducker.parameterBands, 23);
  EXPECT_EQ(harness.decor.REV_filtType[0], NOT_EXIST);
}

TEST(FDKdecorrelateInitTest, RejectsUnsupportedConfigurations) {
  EXPECT_EQ(InitDecor(DECORR_USAC, 71, 0, 0, 1, 0, 0), 1);
  EXPECT_EQ(InitDecor(DECORR_USAC, 71, 0, 1, 0, 0, 0), 1);
  EXPECT_EQ(InitDecor(DECORR_USAC, 71, 0, 0, 0, 1, 0), 1);
  EXPECT_EQ(InitDecor(DECORR_LD, 64, 3, 0, 0, 0, 0), 1);
  EXPECT_EQ(InitDecor(DECORR_LD, 64, 0, 4, 0, 0, 0), 1);
  EXPECT_EQ(InitDecor(DECORR_LD, 71, 0, 0, 0, 0, 0), 1);
  EXPECT_EQ(InitDecor(DECORR_LD, 64, 0, 0, 1, 0, 0), 1);
  EXPECT_EQ(InitDecor(static_cast<FDK_DECORR_TYPE>(99), 71, 0, 0, 0, 0, 0), 1);
}

TEST(FDKdecorrelateApplyTest, AdvancesDelayIndicesForParametricStereo) {
  DecorHarness harness;
  harness.Open();
  ASSERT_EQ(FDKdecorrelateInit_for_test(&harness.decor, 71, DECORR_PS,
                                        DUCKER_AUTOMATIC, 0, 0, 0, 0, 1, 1),
            0);
  std::array<FIXP_DBL, 71> realIn = {};
  std::array<FIXP_DBL, 71> imagIn = {};
  std::array<FIXP_DBL, 71> realOut = {};
  std::array<FIXP_DBL, 71> imagOut = {};
  realIn[0] = FL2FXCONST_DBL(0.125f);
  imagIn[0] = FL2FXCONST_DBL(0.0625f);

  const INT result =
      FDKdecorrelateApply_for_test(&harness.decor, realIn.data(), imagIn.data(),
                                   realOut.data(), imagOut.data(), 0);

  EXPECT_EQ(result, 0);
  EXPECT_EQ(harness.decor.reverbBandDelayBufferIndex[0], 2);
  EXPECT_EQ(harness.decor.reverbBandDelayBufferIndex[1], 2);
  EXPECT_EQ(FDKdecorrelateApply_for_test(nullptr, realIn.data(), imagIn.data(),
                                         realOut.data(), imagOut.data(), 0),
            0);
}

TEST(DuckerCalcEnergyTest, UsesExplicitScaleForNonPsEnergyAccumulation) {
  DUCKER_INSTANCE ducker = {};
  ASSERT_EQ(DuckerInit_for_test(&ducker, 71, 0, DUCKER_MPS, 28, 1), 0);

  std::array<FIXP_DBL, 71> direct = {};
  std::array<FIXP_DBL, 71> reverb = {};
  std::array<FIXP_DBL, 28> energy = {};
  SCHAR nrgScale = 0;

  direct[0] = FL2FXCONST_DBL(0.25f);
  reverb[0] = FL2FXCONST_DBL(0.125f);

  EXPECT_EQ(DuckerCalcEnergy_for_test(&ducker, direct.data(), reverb.data(),
                                      energy.data(), FL2FXCONST_DBL(0.5f),
                                      &nrgScale, 0, 0),
            0);
  EXPECT_NE(energy[0], 0);
  EXPECT_EQ(nrgScale, 0);
}

TEST(FDKdecorrelateHelperTest, ReturnsDirectSignalAddress) {
  DecorHarness harness;
  harness.Open();

  ASSERT_EQ(FDKdecorrelateInit_for_test(&harness.decor, 71, DECORR_PS,
                                        DUCKER_AUTOMATIC, 0, 0, 0, 0, 1, 1),
            0);
  EXPECT_EQ(getAddrDirectSignalMaxVal_for_test(&harness.decor),
            &harness.decor.ducker.maxValDirectData);
}
