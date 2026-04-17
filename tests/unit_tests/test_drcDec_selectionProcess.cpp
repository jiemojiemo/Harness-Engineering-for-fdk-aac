#include <gtest/gtest.h>

#include "drcDec_selectionProcess.h"

namespace {

class SelectionProcessFixture : public ::testing::Test {
 protected:
  void SetUp() override {
    ASSERT_EQ(drcDec_SelectionProcess_Create(&handle_),
              DRCDEC_SELECTION_PROCESS_NO_ERROR);
    ASSERT_NE(handle_, nullptr);
  }

  void TearDown() override {
    if (handle_ != nullptr) {
      EXPECT_EQ(drcDec_SelectionProcess_Delete(&handle_),
                DRCDEC_SELECTION_PROCESS_NO_ERROR);
      EXPECT_EQ(handle_, nullptr);
    }
  }

  HANDLE_DRC_SELECTION_PROCESS handle_ = nullptr;
};

TEST(DrcDecSelectionProcessLifecycleTest, InitAndDeleteRejectInvalidHandles) {
  HANDLE_DRC_SELECTION_PROCESS handle = nullptr;

  EXPECT_EQ(drcDec_SelectionProcess_Init(nullptr),
            DRCDEC_SELECTION_PROCESS_NOT_OK);
  EXPECT_EQ(drcDec_SelectionProcess_Delete(nullptr),
            DRCDEC_SELECTION_PROCESS_INVALID_HANDLE);
  EXPECT_EQ(drcDec_SelectionProcess_Delete(&handle),
            DRCDEC_SELECTION_PROCESS_INVALID_HANDLE);
}

TEST_F(SelectionProcessFixture, InitAndCodecModeValidationCoverValidAndInvalidModes) {
  EXPECT_EQ(drcDec_SelectionProcess_Init(handle_),
            DRCDEC_SELECTION_PROCESS_NO_ERROR);

  EXPECT_EQ(drcDec_SelectionProcess_SetCodecMode(nullptr, SEL_PROC_MPEG_4_AAC),
            DRCDEC_SELECTION_PROCESS_NOT_OK);
  EXPECT_EQ(drcDec_SelectionProcess_SetCodecMode(handle_, SEL_PROC_CODEC_MODE_UNDEFINED),
            DRCDEC_SELECTION_PROCESS_NOT_OK);
  EXPECT_EQ(drcDec_SelectionProcess_SetCodecMode(handle_, SEL_PROC_MPEG_4_AAC),
            DRCDEC_SELECTION_PROCESS_NO_ERROR);
  EXPECT_EQ(drcDec_SelectionProcess_SetCodecMode(handle_, SEL_PROC_MPEG_D_USAC),
            DRCDEC_SELECTION_PROCESS_NO_ERROR);
  EXPECT_EQ(drcDec_SelectionProcess_SetCodecMode(handle_, SEL_PROC_TEST_STFT_DOMAIN),
            DRCDEC_SELECTION_PROCESS_NO_ERROR);
}

TEST_F(SelectionProcessFixture, SetParamValidatesRangesAndTracksDiffForCoreFlags) {
  int diff = 0;

  ASSERT_EQ(drcDec_SelectionProcess_Init(handle_),
            DRCDEC_SELECTION_PROCESS_NO_ERROR);

  EXPECT_EQ(drcDec_SelectionProcess_SetParam(handle_,
                                             SEL_PROC_LOUDNESS_NORMALIZATION_ON,
                                             (FIXP_DBL)2, &diff),
            DRCDEC_SELECTION_PROCESS_PARAM_OUT_OF_RANGE);
  EXPECT_EQ(drcDec_SelectionProcess_SetParam(handle_,
                                             SEL_PROC_LOUDNESS_NORMALIZATION_ON,
                                             (FIXP_DBL)0, &diff),
            DRCDEC_SELECTION_PROCESS_NO_ERROR);
  EXPECT_EQ(drcDec_SelectionProcess_GetParam(handle_,
                                             SEL_PROC_LOUDNESS_NORMALIZATION_ON),
            (FIXP_DBL)0);

  diff = 0;
  EXPECT_EQ(drcDec_SelectionProcess_SetParam(handle_, SEL_PROC_EFFECT_TYPE,
                                             (FIXP_DBL)(-2), &diff),
            DRCDEC_SELECTION_PROCESS_PARAM_OUT_OF_RANGE);
  EXPECT_EQ(drcDec_SelectionProcess_SetParam(handle_, SEL_PROC_EFFECT_TYPE,
                                             (FIXP_DBL)(-1), &diff),
            DRCDEC_SELECTION_PROCESS_NO_ERROR);
  EXPECT_NE(diff, 0);
  EXPECT_EQ(drcDec_SelectionProcess_GetParam(handle_,
                                             SEL_PROC_DYNAMIC_RANGE_CONTROL_ON),
            (FIXP_DBL)0);

  diff = 0;
  EXPECT_EQ(drcDec_SelectionProcess_SetParam(handle_, SEL_PROC_EFFECT_TYPE,
                                             (FIXP_DBL)0, &diff),
            DRCDEC_SELECTION_PROCESS_NO_ERROR);
  EXPECT_NE(diff, 0);
  EXPECT_EQ(drcDec_SelectionProcess_GetParam(handle_,
                                             SEL_PROC_DYNAMIC_RANGE_CONTROL_ON),
            (FIXP_DBL)1);

  EXPECT_EQ(drcDec_SelectionProcess_SetParam(handle_, SEL_PROC_ALBUM_MODE,
                                             (FIXP_DBL)2, nullptr),
            DRCDEC_SELECTION_PROCESS_PARAM_OUT_OF_RANGE);
  EXPECT_EQ(drcDec_SelectionProcess_SetParam(handle_, SEL_PROC_ALBUM_MODE,
                                             (FIXP_DBL)1, nullptr),
            DRCDEC_SELECTION_PROCESS_NO_ERROR);
}

TEST_F(SelectionProcessFixture, SetParamCoversTargetingAndGainRequests) {
  ASSERT_EQ(drcDec_SelectionProcess_Init(handle_),
            DRCDEC_SELECTION_PROCESS_NO_ERROR);

  EXPECT_EQ(drcDec_SelectionProcess_SetParam(handle_, SEL_PROC_TARGET_LAYOUT,
                                             (FIXP_DBL)0, nullptr),
            DRCDEC_SELECTION_PROCESS_PARAM_OUT_OF_RANGE);
  EXPECT_EQ(drcDec_SelectionProcess_SetParam(handle_, SEL_PROC_TARGET_LAYOUT,
                                             (FIXP_DBL)5, nullptr),
            DRCDEC_SELECTION_PROCESS_NO_ERROR);

  EXPECT_EQ(drcDec_SelectionProcess_SetParam(handle_,
                                             SEL_PROC_TARGET_CHANNEL_COUNT,
                                             (FIXP_DBL)9, nullptr),
            DRCDEC_SELECTION_PROCESS_PARAM_OUT_OF_RANGE);
  EXPECT_EQ(drcDec_SelectionProcess_SetParam(handle_,
                                             SEL_PROC_TARGET_CHANNEL_COUNT,
                                             (FIXP_DBL)2, nullptr),
            DRCDEC_SELECTION_PROCESS_NO_ERROR);

  EXPECT_EQ(drcDec_SelectionProcess_SetParam(handle_, SEL_PROC_BASE_CHANNEL_COUNT,
                                             (FIXP_DBL)(-1), nullptr),
            DRCDEC_SELECTION_PROCESS_PARAM_OUT_OF_RANGE);
  EXPECT_EQ(drcDec_SelectionProcess_SetParam(handle_, SEL_PROC_BASE_CHANNEL_COUNT,
                                             (FIXP_DBL)6, nullptr),
            DRCDEC_SELECTION_PROCESS_NO_ERROR);

  EXPECT_EQ(drcDec_SelectionProcess_SetParam(handle_, SEL_PROC_SAMPLE_RATE,
                                             (FIXP_DBL)(-1), nullptr),
            DRCDEC_SELECTION_PROCESS_PARAM_OUT_OF_RANGE);
  EXPECT_EQ(drcDec_SelectionProcess_SetParam(handle_, SEL_PROC_SAMPLE_RATE,
                                             (FIXP_DBL)48000, nullptr),
            DRCDEC_SELECTION_PROCESS_NO_ERROR);

  EXPECT_EQ(drcDec_SelectionProcess_SetParam(handle_, SEL_PROC_BOOST,
                                             FL2FXCONST_DBL(0.6f), nullptr),
            DRCDEC_SELECTION_PROCESS_PARAM_OUT_OF_RANGE);
  EXPECT_EQ(drcDec_SelectionProcess_SetParam(handle_, SEL_PROC_BOOST,
                                             FL2FXCONST_DBL(0.25f), nullptr),
            DRCDEC_SELECTION_PROCESS_NO_ERROR);

  EXPECT_EQ(drcDec_SelectionProcess_SetParam(handle_, SEL_PROC_COMPRESS,
                                             FL2FXCONST_DBL(0.6f), nullptr),
            DRCDEC_SELECTION_PROCESS_PARAM_OUT_OF_RANGE);
  EXPECT_EQ(drcDec_SelectionProcess_SetParam(handle_, SEL_PROC_COMPRESS,
                                             FL2FXCONST_DBL(0.25f), nullptr),
            DRCDEC_SELECTION_PROCESS_NO_ERROR);

  EXPECT_EQ(drcDec_SelectionProcess_SetParam(
                handle_, static_cast<SEL_PROC_USER_PARAM>(999), (FIXP_DBL)0,
                nullptr),
            DRCDEC_SELECTION_PROCESS_INVALID_PARAM);
  EXPECT_EQ(drcDec_SelectionProcess_GetParam(handle_, SEL_PROC_ALBUM_MODE),
            (FIXP_DBL)0);
}

}  // namespace
