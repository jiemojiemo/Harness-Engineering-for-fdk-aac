#include <array>

#include <gtest/gtest.h>

#include "sacenc_paramextract.h"

namespace {

class TtoBoxHandle {
 public:
  TtoBoxHandle() { EXPECT_EQ(fdk_sacenc_createTtoBox(&handle_), SACENC_OK); }

  ~TtoBoxHandle() {
    if (handle_ != nullptr) {
      EXPECT_EQ(fdk_sacenc_destroyTtoBox(&handle_), SACENC_OK);
    }
  }

  HANDLE_TTO_BOX get() const { return handle_; }

 private:
  HANDLE_TTO_BOX handle_ = nullptr;
};

TTO_BOX_CONFIG MakeConfig(BOX_SUBBAND_CONFIG subband_config,
                          BOX_QUANTMODE quant_mode) {
  TTO_BOX_CONFIG config = {};
  config.subbandConfig = subband_config;
  config.boxQuantMode = quant_mode;
  config.nHybridBandsMax = 64;
  return config;
}

}  // namespace

TEST(SacencCldQuantOffsetTest, ReturnsCoarseOffsetWhenCoarseQuantizationEnabled) {
  EXPECT_EQ(fdk_sacenc_getCldQuantOffset(1), OFFSET_CLD_QUANT_COARSE);
}

TEST(SacencCldQuantOffsetTest, ReturnsFineOffsetWhenCoarseQuantizationDisabled) {
  EXPECT_EQ(fdk_sacenc_getCldQuantOffset(0), OFFSET_CLD_QUANT_FINE);
}

TEST(SacencIccQuantOffsetTest, ReturnsCoarseOffsetWhenCoarseQuantizationEnabled) {
  EXPECT_EQ(fdk_sacenc_getIccQuantOffset(1), OFFSET_ICC_QUANT_COARSE);
}

TEST(SacencIccQuantOffsetTest, ReturnsFineOffsetWhenCoarseQuantizationDisabled) {
  EXPECT_EQ(fdk_sacenc_getIccQuantOffset(0), OFFSET_ICC_QUANT_FINE);
}

TEST(SacencCldQuantLevelsTest, ReturnsCoarseLevelCountWhenCoarseQuantizationEnabled) {
  EXPECT_EQ(fdk_sacenc_getNumberCldQuantLevels(1), MAX_CLD_QUANT_COARSE);
}

TEST(SacencCldQuantLevelsTest, ReturnsFineLevelCountWhenCoarseQuantizationDisabled) {
  EXPECT_EQ(fdk_sacenc_getNumberCldQuantLevels(0), MAX_CLD_QUANT_FINE);
}

TEST(SacencIccQuantLevelsTest, ReturnsCoarseLevelCountWhenCoarseQuantizationEnabled) {
  EXPECT_EQ(fdk_sacenc_getNumberIccQuantLevels(1), MAX_ICC_QUANT_COARSE);
}

TEST(SacencIccQuantLevelsTest, ReturnsFineLevelCountWhenCoarseQuantizationDisabled) {
  EXPECT_EQ(fdk_sacenc_getNumberIccQuantLevels(0), MAX_ICC_QUANT_FINE);
}

TEST(SacencParamextractLifecycleTest, CreateRejectsNullHandlePointer) {
  EXPECT_EQ(fdk_sacenc_createTtoBox(nullptr), SACENC_INVALID_HANDLE);
}

TEST(SacencParamextractLifecycleTest, DestroyClearsAllocatedHandleAndAcceptsNullHandleValue) {
  HANDLE_TTO_BOX handle = nullptr;

  EXPECT_EQ(fdk_sacenc_destroyTtoBox(&handle), SACENC_OK);

  ASSERT_EQ(fdk_sacenc_createTtoBox(&handle), SACENC_OK);
  ASSERT_NE(handle, nullptr);

  EXPECT_EQ(fdk_sacenc_destroyTtoBox(&handle), SACENC_OK);
  EXPECT_EQ(handle, nullptr);
}

TEST(SacencParamextractInitTest, RejectsMissingHandleConfigurationOrOffsets) {
  TtoBoxHandle handle;
  TTO_BOX_CONFIG config = MakeConfig(BOX_SUBBANDS_4, BOX_QUANTMODE_FINE);
  std::array<UCHAR, MAX_NUM_PARAM_BANDS> offsets = {};

  EXPECT_EQ(fdk_sacenc_initTtoBox(nullptr, &config, offsets.data()),
            SACENC_INVALID_HANDLE);
  EXPECT_EQ(fdk_sacenc_initTtoBox(handle.get(), nullptr, offsets.data()),
            SACENC_INVALID_HANDLE);
  EXPECT_EQ(fdk_sacenc_initTtoBox(handle.get(), &config, nullptr),
            SACENC_INVALID_HANDLE);
}

TEST(SacencParamextractInitTest, RejectsReservedQuantMode) {
  TtoBoxHandle handle;
  TTO_BOX_CONFIG config =
      MakeConfig(BOX_SUBBANDS_7, BOX_QUANTMODE_RESERVED3);
  std::array<UCHAR, MAX_NUM_PARAM_BANDS> offsets = {};

  ASSERT_NE(handle.get(), nullptr);
  EXPECT_EQ(fdk_sacenc_initTtoBox(handle.get(), &config, offsets.data()),
            SACENC_INIT_ERROR);
}

TEST(SacencParamextractInitTest, AcceptsFineAndCoarseConfigurations) {
  TtoBoxHandle fine_handle;
  TtoBoxHandle coarse_handle;
  TTO_BOX_CONFIG fine_config = MakeConfig(BOX_SUBBANDS_4, BOX_QUANTMODE_FINE);
  TTO_BOX_CONFIG coarse_config =
      MakeConfig(BOX_SUBBANDS_23, BOX_QUANTMODE_EBQ2);
  coarse_config.bUseCoarseQuantCld = 1;
  coarse_config.bUseCoarseQuantIcc = 1;
  coarse_config.bUseCoherenceIccOnly = 1;
  coarse_config.bFrameKeep = 1;
  std::array<UCHAR, MAX_NUM_PARAM_BANDS> fine_offsets = {};
  std::array<UCHAR, MAX_NUM_PARAM_BANDS> coarse_offsets = {};

  ASSERT_NE(fine_handle.get(), nullptr);
  EXPECT_EQ(
      fdk_sacenc_initTtoBox(fine_handle.get(), &fine_config, fine_offsets.data()),
      SACENC_OK);

  ASSERT_NE(coarse_handle.get(), nullptr);
  EXPECT_EQ(fdk_sacenc_initTtoBox(coarse_handle.get(), &coarse_config,
                                  coarse_offsets.data()),
            SACENC_OK);
}

TEST(SacencParamextractApplyTest, RejectsMissingHandlesAndOutputBuffers) {
  TtoBoxHandle handle;
  TTO_BOX_CONFIG config = MakeConfig(BOX_SUBBANDS_4, BOX_QUANTMODE_FINE);
  std::array<UCHAR, MAX_NUM_PARAM_BANDS> offsets = {};
  std::array<SCHAR, MAX_NUM_PARAM_BANDS> icc = {};
  std::array<SCHAR, MAX_NUM_PARAM_BANDS> cld = {};
  UCHAR icc_coarse = 0;
  UCHAR cld_coarse = 0;
  INT scale_ch1 = 0;
  INT scale_ch2 = 0;

  ASSERT_EQ(fdk_sacenc_initTtoBox(handle.get(), &config, offsets.data()),
            SACENC_OK);

  EXPECT_EQ(fdk_sacenc_applyTtoBox(nullptr, 1, 0, 0, nullptr, nullptr, icc.data(),
                                   &icc_coarse, cld.data(), &cld_coarse, 0,
                                   &scale_ch1, &scale_ch2),
            SACENC_INVALID_HANDLE);
  EXPECT_EQ(fdk_sacenc_applyTtoBox(handle.get(), 1, 0, 0, nullptr, nullptr,
                                   icc.data(), &icc_coarse, cld.data(),
                                   &cld_coarse, 0, &scale_ch1, &scale_ch2),
            SACENC_INVALID_HANDLE);
  EXPECT_EQ(fdk_sacenc_applyTtoBox(handle.get(), 1, 0, 0,
                                   reinterpret_cast<const FIXP_DPK *const *const>(
                                       offsets.data()),
                                   reinterpret_cast<const FIXP_DPK *const *const>(
                                       offsets.data()),
                                   nullptr, &icc_coarse, cld.data(),
                                   &cld_coarse, 0, &scale_ch1, &scale_ch2),
            SACENC_INVALID_HANDLE);
  EXPECT_EQ(fdk_sacenc_applyTtoBox(handle.get(), 1, 0, 0,
                                   reinterpret_cast<const FIXP_DPK *const *const>(
                                       offsets.data()),
                                   reinterpret_cast<const FIXP_DPK *const *const>(
                                       offsets.data()),
                                   icc.data(), nullptr, cld.data(), &cld_coarse,
                                   0, &scale_ch1, &scale_ch2),
            SACENC_INVALID_HANDLE);
  EXPECT_EQ(fdk_sacenc_applyTtoBox(handle.get(), 1, 0, 0,
                                   reinterpret_cast<const FIXP_DPK *const *const>(
                                       offsets.data()),
                                   reinterpret_cast<const FIXP_DPK *const *const>(
                                       offsets.data()),
                                   icc.data(), &icc_coarse, nullptr, &cld_coarse,
                                   0, &scale_ch1, &scale_ch2),
            SACENC_INVALID_HANDLE);
  EXPECT_EQ(fdk_sacenc_applyTtoBox(handle.get(), 1, 0, 0,
                                   reinterpret_cast<const FIXP_DPK *const *const>(
                                       offsets.data()),
                                   reinterpret_cast<const FIXP_DPK *const *const>(
                                       offsets.data()),
                                   icc.data(), &icc_coarse, cld.data(), nullptr,
                                   0, &scale_ch1, &scale_ch2),
            SACENC_INVALID_HANDLE);
}

TEST(SacencParamextractApplyTest, RejectsHybridBandCountOutsideConfiguredRange) {
  TtoBoxHandle handle;
  TTO_BOX_CONFIG config = MakeConfig(BOX_SUBBANDS_5, BOX_QUANTMODE_FINE);
  std::array<UCHAR, MAX_NUM_PARAM_BANDS> offsets = {};
  std::array<std::array<FIXP_DPK, 64>, 1> hybrid1 = {};
  std::array<std::array<FIXP_DPK, 64>, 1> hybrid2 = {};
  const FIXP_DPK *hybrid1_ptrs[] = {hybrid1[0].data()};
  const FIXP_DPK *hybrid2_ptrs[] = {hybrid2[0].data()};
  std::array<SCHAR, MAX_NUM_PARAM_BANDS> icc = {};
  std::array<SCHAR, MAX_NUM_PARAM_BANDS> cld = {};
  UCHAR icc_coarse = 0;
  UCHAR cld_coarse = 0;
  INT scale_ch1 = 0;
  INT scale_ch2 = 0;

  config.nHybridBandsMax = 8;
  ASSERT_EQ(fdk_sacenc_initTtoBox(handle.get(), &config, offsets.data()),
            SACENC_OK);

  EXPECT_EQ(fdk_sacenc_applyTtoBox(handle.get(), 1, 0, 9, hybrid1_ptrs,
                                   hybrid2_ptrs, icc.data(), &icc_coarse,
                                   cld.data(), &cld_coarse, 0, &scale_ch1,
                                   &scale_ch2),
            SACENC_INVALID_CONFIG);
}

TEST(SacencParamextractMappingTest, ReturnsExpectedParameterBandForSupportedLayouts) {
  EXPECT_EQ(fdk_sacenc_subband2ParamBand(BOX_SUBBANDS_4, 0), 0);
  EXPECT_EQ(fdk_sacenc_subband2ParamBand(BOX_SUBBANDS_4, 2), 1);
  EXPECT_EQ(fdk_sacenc_subband2ParamBand(BOX_SUBBANDS_4, 22), 2);
  EXPECT_EQ(fdk_sacenc_subband2ParamBand(BOX_SUBBANDS_4, 23), 3);

  EXPECT_EQ(fdk_sacenc_subband2ParamBand(BOX_SUBBANDS_23, 11), 11);
  EXPECT_EQ(fdk_sacenc_subband2ParamBand(BOX_SUBBANDS_23, 12), 12);
  EXPECT_EQ(fdk_sacenc_subband2ParamBand(BOX_SUBBANDS_23, 13), 12);
  EXPECT_EQ(fdk_sacenc_subband2ParamBand(BOX_SUBBANDS_23, 63), 22);
}

TEST(SacencParamextractMappingTest, RejectsInvalidLayoutAndOutOfRangeSubband) {
  EXPECT_EQ(fdk_sacenc_subband2ParamBand(BOX_SUBBANDS_INVALID, 0), -1);
  EXPECT_EQ(fdk_sacenc_subband2ParamBand(BOX_SUBBANDS_7, -1), -1);
  EXPECT_EQ(fdk_sacenc_subband2ParamBand(BOX_SUBBANDS_7, 64), -1);
}

TEST(SacencParamextractMappingTest, CalculatesParameterBandOffsetsForSeveralLayouts) {
  std::array<UCHAR, MAX_NUM_PARAM_BANDS> offsets = {};

  fdk_sacenc_calcParameterBand2HybridBandOffset(BOX_SUBBANDS_4, 64,
                                                offsets.data());
  EXPECT_EQ(offsets[0], 2);
  EXPECT_EQ(offsets[1], 6);
  EXPECT_EQ(offsets[2], 23);
  EXPECT_EQ(offsets[3], 64);

  offsets.fill(0);
  fdk_sacenc_calcParameterBand2HybridBandOffset(BOX_SUBBANDS_7, 64,
                                                offsets.data());
  EXPECT_EQ(offsets[0], 1);
  EXPECT_EQ(offsets[1], 2);
  EXPECT_EQ(offsets[2], 4);
  EXPECT_EQ(offsets[3], 8);
  EXPECT_EQ(offsets[4], 14);
  EXPECT_EQ(offsets[5], 23);
  EXPECT_EQ(offsets[6], 64);
}

TEST(SacencParamextractMappingTest, ReturnsSharedImaginarySignTable) {
  const INT *signs = fdk_sacenc_getSubbandImagSign();

  ASSERT_NE(signs, nullptr);
  EXPECT_EQ(signs[0], 1);
  EXPECT_EQ(signs[31], 1);
  EXPECT_EQ(signs[63], 1);
}
