#include <array>

#include <gtest/gtest.h>

#include "../../libSACdec/src/sac_stp.h"
#include "../../libSACdec/src/sac_stp_internal.h"

namespace {

struct StpHarness {
  spatialDec self = {};
  std::array<FIXP_DBL, 40> dryReal0 = {};
  std::array<FIXP_DBL, 40> dryImag0 = {};
  std::array<FIXP_DBL, 40> wetReal0 = {};
  std::array<FIXP_DBL, 40> wetImag0 = {};
  std::array<FIXP_DBL, 40> dryReal1 = {};
  std::array<FIXP_DBL, 40> dryImag1 = {};
  std::array<FIXP_DBL, 40> wetReal1 = {};
  std::array<FIXP_DBL, 40> wetImag1 = {};
  FIXP_DBL *dryRealPtrs[2] = {dryReal0.data(), dryReal1.data()};
  FIXP_DBL *dryImagPtrs[2] = {dryImag0.data(), dryImag1.data()};
  FIXP_DBL *wetRealPtrs[2] = {wetReal0.data(), wetReal1.data()};
  FIXP_DBL *wetImagPtrs[2] = {wetImag0.data(), wetImag1.data()};
  STP_DEC stp = {};

  StpHarness() {
    self.hybOutputRealDry__FDK = dryRealPtrs;
    self.hybOutputImagDry__FDK = dryImagPtrs;
    self.hybOutputRealWet__FDK = wetRealPtrs;
    self.hybOutputImagWet__FDK = wetImagPtrs;
    self.hStpDec = &stp;
    self.numInputChannels = MAX_INPUT_CHANNELS;
    self.numOutputChannels = 2;
    self.hybridBands = BP_GF_SIZE;
    self.treeConfig = 999;
    self.clipProtectGainSF__FDK = 0;
    stp.BP = BP__FDK;
    stp.BP_GF = BP_GF__FDK;
  }
};

}  // namespace

TEST(SacStpCombineSignalTest, AddsWetSignalIntoDrySignalInPlace) {
  std::array<FIXP_DBL, 3> dryReal = {1, 2, 3};
  std::array<FIXP_DBL, 3> dryImag = {4, 5, 6};
  std::array<FIXP_DBL, 3> wetReal = {10, 20, 30};
  std::array<FIXP_DBL, 3> wetImag = {40, 50, 60};

  combineSignalCplx(dryReal.data(), dryImag.data(), wetReal.data(),
                    wetImag.data(), 3);

  EXPECT_EQ(dryReal, (std::array<FIXP_DBL, 3>{10, 22, 32}));
  EXPECT_EQ(dryImag, (std::array<FIXP_DBL, 3>{44, 54, 66}));
}

TEST(SacStpCombineSignalTest, ScaleHelpersPreserveDrySignalWhenScaleIsZero) {
  std::array<FIXP_DBL, 2> dryReal1 = {8, 12};
  std::array<FIXP_DBL, 2> dryImag1 = {16, 20};
  std::array<FIXP_DBL, 2> wetReal1 = {100, 200};
  std::array<FIXP_DBL, 2> wetImag1 = {300, 400};
  std::array<FIXP_DBL, 2> dryReal2 = dryReal1;
  std::array<FIXP_DBL, 2> dryImag2 = dryImag1;
  std::array<FIXP_DBL, 2> wetReal2 = wetReal1;
  std::array<FIXP_DBL, 2> wetImag2 = wetImag1;
  std::array<FIXP_CFG, 2> bp = {FL2FXCONST_DBL(0.5f), FL2FXCONST_DBL(0.25f)};

  combineSignalCplxScale1(dryReal1.data(), dryImag1.data(), wetReal1.data(),
                          wetImag1.data(), bp.data(), 0, 2);
  combineSignalCplxScale2(dryReal2.data(), dryImag2.data(), wetReal2.data(),
                          wetImag2.data(), 0, 2);

  EXPECT_EQ(dryReal1, (std::array<FIXP_DBL, 2>{8, 12}));
  EXPECT_EQ(dryImag1, (std::array<FIXP_DBL, 2>{16, 20}));
  EXPECT_EQ(dryReal2, (std::array<FIXP_DBL, 2>{8, 12}));
  EXPECT_EQ(dryImag2, (std::array<FIXP_DBL, 2>{16, 20}));
}

TEST(SacStpLifecycleTest, CreateAllocatesHandle) {
  HANDLE_STP_DEC handle = nullptr;

  ASSERT_EQ(subbandTPCreate(&handle), MPS_OK);
  ASSERT_NE(handle, nullptr);
  subbandTPDestroy(&handle);
  EXPECT_EQ(handle, nullptr);
}

TEST(SacStpLifecycleTest, InitResetsStateToKnownDefaults) {
  HANDLE_STP_DEC handle = nullptr;

  ASSERT_EQ(subbandTPCreate(&handle), MPS_OK);
  ASSERT_NE(handle, nullptr);
  ASSERT_EQ(subbandTPInit(handle), MPS_OK);

  for (int ch = 0; ch < MAX_OUTPUT_CHANNELS; ++ch) {
    EXPECT_EQ(handle->prev_tp_scale[ch], FL2FXCONST_DBL(1.0f / (1 << SF_SCALE)));
    EXPECT_EQ(handle->oldWetEnerLD64[ch], FL2FXCONST_DBL(0.0f));
  }
  for (int ch = 0; ch < MAX_INPUT_CHANNELS; ++ch) {
    EXPECT_EQ(handle->oldDryEnerLD64[ch], FL2FXCONST_DBL(0.0f));
  }
  EXPECT_EQ(handle->BP, BP__FDK);
  EXPECT_EQ(handle->BP_GF, BP_GF__FDK);
  EXPECT_EQ(handle->update_old_ener, 0);

  subbandTPDestroy(&handle);
  EXPECT_EQ(handle, nullptr);
}

TEST(SacStpLifecycleTest, DestroyIgnoresNullHandlePointer) {
  subbandTPDestroy(nullptr);
}

TEST(SacStpApplyTest, RejectsUnsupportedTreeConfig) {
  StpHarness harness;
  SPATIAL_BS_FRAME frame = {};

  const SACDEC_ERROR result = subbandTPApply(&harness.self, &frame);

  EXPECT_EQ(result, MPS_WRONG_TREECONFIG);
}

TEST(SacStpApplyTest, IncrementsEnergyUpdateCounterBeforeReturningTreeConfigError) {
  StpHarness harness;
  SPATIAL_BS_FRAME frame = {};

  EXPECT_EQ(harness.stp.update_old_ener, 0);
  EXPECT_EQ(subbandTPApply(&harness.self, &frame), MPS_WRONG_TREECONFIG);
  EXPECT_EQ(harness.stp.update_old_ener, 1);
}

TEST(SacStpApplyTest, RefreshesStoredEnergiesBeforeRejectingUnsupportedTreeConfig) {
  StpHarness harness;
  SPATIAL_BS_FRAME frame = {};
  harness.stp.update_old_ener = STP_UPDATE_ENERGY_RATE;
  harness.stp.runDryEner[0] = FL2FXCONST_DBL(0.25f);
  harness.stp.runWetEner[0] = FL2FXCONST_DBL(0.75f);
  harness.stp.runWetEner[1] = FL2FXCONST_DBL(0.125f);

  const SACDEC_ERROR result = subbandTPApply(&harness.self, &frame);

  EXPECT_EQ(result, MPS_WRONG_TREECONFIG);
  EXPECT_EQ(harness.stp.update_old_ener, 1);
  EXPECT_NE(harness.stp.oldDryEnerLD64[0], FL2FXCONST_DBL(0.0f));
  EXPECT_NE(harness.stp.oldWetEnerLD64[0], FL2FXCONST_DBL(0.0f));
  EXPECT_NE(harness.stp.oldWetEnerLD64[1], FL2FXCONST_DBL(0.0f));
}
