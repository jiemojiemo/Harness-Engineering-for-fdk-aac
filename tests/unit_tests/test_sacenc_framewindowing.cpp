#include <array>

#include <gtest/gtest.h>

#define fdk_sacenc_frameWindow_Create fdk_sacenc_frameWindow_Create_for_test
#define fdk_sacenc_frameWindow_Init fdk_sacenc_frameWindow_Init_for_test
#define fdk_sacenc_frameWindow_Destroy fdk_sacenc_frameWindow_Destroy_for_test
#define fdk_sacenc_frameWindow_GetWindow fdk_sacenc_frameWindow_GetWindow_for_test
#define fdk_sacenc_analysisWindowing fdk_sacenc_analysisWindowing_for_test
#include "../../libSACenc/src/sacenc_framewindowing.cpp"
#undef fdk_sacenc_frameWindow_Create
#undef fdk_sacenc_frameWindow_Init
#undef fdk_sacenc_frameWindow_Destroy
#undef fdk_sacenc_frameWindow_GetWindow
#undef fdk_sacenc_analysisWindowing

namespace {

constexpr FIXP_WIN kWinMax = FX_DBL2FX_WIN((FIXP_DBL)MAXVAL_DBL);

FIXP_DPK MakeDpk(FIXP_DBL re, FIXP_DBL im) {
  FIXP_DPK value = {};
  value.v.re = re;
  value.v.im = im;
  return value;
}

class FrameWindowHandle {
 public:
  FrameWindowHandle() {
    EXPECT_EQ(fdk_sacenc_frameWindow_Create_for_test(&handle_), SACENC_OK);
  }

  ~FrameWindowHandle() {
    if (handle_ != nullptr) {
      EXPECT_EQ(fdk_sacenc_frameWindow_Destroy_for_test(&handle_), SACENC_OK);
    }
  }

  HANDLE_FRAMEWINDOW get() const { return handle_; }

  FRAMEWINDOW* raw() const { return handle_; }

 private:
  HANDLE_FRAMEWINDOW handle_ = nullptr;
};

TEST(SacencFrameWindowTaperTest, CalcTaperWinBuildsAscendingRampAndTerminalUnity) {
  std::array<FIXP_WIN, 5> taper = {};

  calcTaperWin(taper.data(), 4);

  EXPECT_EQ(taper[0], FIXP_WIN(0));
  EXPECT_LT(taper[0], taper[1]);
  EXPECT_LT(taper[1], taper[2]);
  EXPECT_LT(taper[2], taper[3]);
  EXPECT_EQ(taper[4], kWinMax);
}

TEST(SacencFrameWindowListTest, ResetRejectsNullAndReinitializesEntries) {
  FRAMEWIN_LIST list = {};
  list.n = 2;
  list.dat[0].slot = 3;
  list.dat[0].hold = FW_HOLD;
  list.dat[1].slot = 7;
  list.dat[1].hold = FW_HOLD;

  EXPECT_EQ(FrameWinList_Reset(nullptr), SACENC_INVALID_HANDLE);
  ASSERT_EQ(FrameWinList_Reset(&list), SACENC_OK);

  EXPECT_EQ(list.n, 0);
  for (int i = 0; i < MAX_NUM_PARAMS; ++i) {
    EXPECT_EQ(list.dat[i].slot, -1);
    EXPECT_EQ(list.dat[i].hold, FW_INTP);
  }
}

TEST(SacencFrameWindowListTest, AddRejectsNullOverflowAndDescendingSlots) {
  FRAMEWIN_LIST list = {};

  EXPECT_EQ(FrameWindowList_Add(nullptr, 0, FW_INTP), SACENC_INVALID_HANDLE);
  ASSERT_EQ(FrameWindowList_Add(&list, 1, FW_HOLD), SACENC_OK);
  EXPECT_EQ(FrameWindowList_Add(&list, 0, FW_INTP), SACENC_PARAM_ERROR);
  ASSERT_EQ(FrameWindowList_Add(&list, 2, FW_INTP), SACENC_OK);
  EXPECT_EQ(FrameWindowList_Add(&list, 3, FW_INTP), SACENC_PARAM_ERROR);
}

TEST(SacencFrameWindowListTest, RemoveRejectsInvalidIndexAndShiftsEntries) {
  FRAMEWIN_LIST list = {};
  list.n = 2;
  list.dat[0].slot = 1;
  list.dat[0].hold = FW_HOLD;
  list.dat[1].slot = 3;
  list.dat[1].hold = FW_INTP;

  EXPECT_EQ(FrameWindowList_Remove(nullptr, 0), SACENC_INVALID_HANDLE);
  EXPECT_EQ(FrameWindowList_Remove(&list, -1), SACENC_PARAM_ERROR);
  EXPECT_EQ(FrameWindowList_Remove(&list, MAX_NUM_PARAMS), SACENC_PARAM_ERROR);
  ASSERT_EQ(FrameWindowList_Remove(&list, 0), SACENC_OK);

  EXPECT_EQ(list.n, 1);
  EXPECT_EQ(list.dat[0].slot, 3);
  EXPECT_EQ(list.dat[0].hold, FW_INTP);
}

TEST(SacencFrameWindowListTest, RemoveLastEntryClearsTailAndLimitDropsOutOfRangeSlots) {
  FRAMEWIN_LIST list = {};
  list.n = 2;
  list.dat[0].slot = -1;
  list.dat[0].hold = FW_HOLD;
  list.dat[1].slot = 5;
  list.dat[1].hold = FW_INTP;

  EXPECT_EQ(FrameWindowList_Limit(nullptr, 0, 2), SACENC_INVALID_HANDLE);
  ASSERT_EQ(FrameWindowList_Limit(&list, 0, 2), SACENC_OK);
  EXPECT_EQ(list.n, 0);

  list.n = 2;
  list.dat[0].slot = 1;
  list.dat[0].hold = FW_HOLD;
  list.dat[1].slot = 4;
  list.dat[1].hold = FW_INTP;

  ASSERT_EQ(FrameWindowList_Remove(&list, MAX_NUM_PARAMS - 1), SACENC_OK);
  EXPECT_EQ(list.n, 1);
  EXPECT_EQ(list.dat[MAX_NUM_PARAMS - 1].slot, -1);
  EXPECT_EQ(list.dat[MAX_NUM_PARAMS - 1].hold, FW_INTP);
}

TEST(SacencFrameWindowLifecycleTest,
     CreateInitAndDestroyValidateArgumentsAndPopulateState) {
  HANDLE_FRAMEWINDOW handle = nullptr;
  FRAMEWINDOW_CONFIG invalid_config = {};
  invalid_config.nTimeSlotsMax = -1;
  FRAMEWINDOW_CONFIG config = {};
  config.nTimeSlotsMax = 8;
  config.bFrameKeep = 1;

  EXPECT_EQ(fdk_sacenc_frameWindow_Create_for_test(nullptr),
            SACENC_INVALID_HANDLE);
  ASSERT_EQ(fdk_sacenc_frameWindow_Create_for_test(&handle), SACENC_OK);
  ASSERT_NE(handle, nullptr);

  EXPECT_EQ(
      fdk_sacenc_frameWindow_Init_for_test(nullptr, &config),
      SACENC_INVALID_HANDLE);
  EXPECT_EQ(
      fdk_sacenc_frameWindow_Init_for_test(handle, nullptr),
      SACENC_INVALID_HANDLE);
  EXPECT_EQ(fdk_sacenc_frameWindow_Init_for_test(handle, &invalid_config),
            SACENC_INIT_ERROR);
  ASSERT_EQ(fdk_sacenc_frameWindow_Init_for_test(handle, &config), SACENC_OK);

  auto* frame = reinterpret_cast<FRAMEWINDOW*>(handle);
  EXPECT_EQ(frame->nTimeSlotsMax, 8);
  EXPECT_EQ(frame->bFrameKeep, 1);
  EXPECT_EQ(frame->startSlope, 0);
  EXPECT_EQ(frame->stopSlope, 11);
  EXPECT_EQ(frame->startRect, 4);
  EXPECT_EQ(frame->stopRect, 8);
  EXPECT_EQ(frame->taperSynLen, 4);
  EXPECT_EQ(frame->taperAnaLen, 4);
  EXPECT_EQ(frame->pTaperSyn__FDK[0], FIXP_WIN(0));
  EXPECT_EQ(frame->pTaperSyn__FDK[4], kWinMax);
  EXPECT_EQ(frame->pTaperAna__FDK[0], kWinMax);
  EXPECT_EQ(frame->pTaperAna__FDK[3], kWinMax);

  EXPECT_EQ(fdk_sacenc_frameWindow_Destroy_for_test(&handle), SACENC_OK);
  EXPECT_EQ(handle, nullptr);
  EXPECT_EQ(fdk_sacenc_frameWindow_Destroy_for_test(&handle), SACENC_OK);
}

TEST(SacencFrameWindowGetWindowTest, RejectsMissingPointersAndUnsupportedTimeSlots) {
  FrameWindowHandle handle;
  FRAMEWINDOW_CONFIG config = {};
  config.nTimeSlotsMax = 8;
  ASSERT_EQ(fdk_sacenc_frameWindow_Init_for_test(handle.get(), &config),
            SACENC_OK);

  INT tr_pos[MAX_NUM_PARAMS] = {-1, -1};
  FRAMINGINFO framing_info = {};
  FRAMEWIN_LIST frame_list = {};
  std::array<FIXP_WIN, 24> window0 = {};
  std::array<FIXP_WIN, 24> window1 = {};
  FIXP_WIN* windows[MAX_NUM_PARAMS] = {window0.data(), window1.data()};

  EXPECT_EQ(fdk_sacenc_frameWindow_GetWindow_for_test(
                nullptr, tr_pos, 8, &framing_info, windows, &frame_list, 0),
            SACENC_INVALID_HANDLE);
  EXPECT_EQ(fdk_sacenc_frameWindow_GetWindow_for_test(
                handle.get(), nullptr, 8, &framing_info, windows, &frame_list, 0),
            SACENC_INVALID_HANDLE);
  EXPECT_EQ(fdk_sacenc_frameWindow_GetWindow_for_test(
                handle.get(), tr_pos, 8, nullptr, windows, &frame_list, 0),
            SACENC_INVALID_HANDLE);
  EXPECT_EQ(fdk_sacenc_frameWindow_GetWindow_for_test(
                handle.get(), tr_pos, 8, &framing_info, nullptr, &frame_list, 0),
            SACENC_INVALID_HANDLE);
  EXPECT_EQ(fdk_sacenc_frameWindow_GetWindow_for_test(
                handle.get(), tr_pos, 8, &framing_info, windows, nullptr, 0),
            SACENC_INVALID_HANDLE);

  FIXP_WIN* invalid_windows[MAX_NUM_PARAMS] = {window0.data(), nullptr};
  EXPECT_EQ(fdk_sacenc_frameWindow_GetWindow_for_test(
                handle.get(), tr_pos, 8, &framing_info, invalid_windows,
                &frame_list, 0),
            SACENC_INVALID_HANDLE);
  EXPECT_EQ(fdk_sacenc_frameWindow_GetWindow_for_test(
                handle.get(), tr_pos, 9, &framing_info, windows, &frame_list, 0),
            SACENC_INVALID_CONFIG);
  EXPECT_EQ(fdk_sacenc_frameWindow_GetWindow_for_test(
                handle.get(), tr_pos, -1, &framing_info, windows, &frame_list, 0),
            SACENC_INVALID_CONFIG);
}

TEST(SacencFrameWindowGetWindowTest,
     WithoutTransientsUsesFixedFramingAndTrailingZeroSlope) {
  FrameWindowHandle handle;
  FRAMEWINDOW_CONFIG config = {};
  config.nTimeSlotsMax = 8;
  ASSERT_EQ(fdk_sacenc_frameWindow_Init_for_test(handle.get(), &config),
            SACENC_OK);

  INT tr_pos[MAX_NUM_PARAMS] = {-1, -1};
  FRAMINGINFO framing_info = {};
  FRAMEWIN_LIST frame_list = {};
  std::array<FIXP_WIN, 24> window0 = {};
  std::array<FIXP_WIN, 24> window1 = {};
  FIXP_WIN* windows[MAX_NUM_PARAMS] = {window0.data(), window1.data()};

  ASSERT_EQ(fdk_sacenc_frameWindow_GetWindow_for_test(
                handle.get(), tr_pos, 8, &framing_info, windows, &frame_list, 0),
            SACENC_OK);

  EXPECT_EQ(frame_list.n, 1);
  EXPECT_EQ(frame_list.dat[0].slot, 7);
  EXPECT_EQ(frame_list.dat[0].hold, FW_INTP);
  EXPECT_EQ(framing_info.numParamSets, 1);
  EXPECT_EQ(framing_info.bsFramingType, 0);
  EXPECT_EQ(framing_info.bsParamSlots[0], 7);
  for (int i = 0; i < 12; ++i) {
    EXPECT_EQ(window0[i], kWinMax);
  }
  for (int i = 12; i < 16; ++i) {
    EXPECT_EQ(window0[i], FIXP_WIN(0));
  }
}

TEST(SacencFrameWindowGetWindowTest,
     LeftAndRightTransientsProduceVariableFramingAndSegmentedWindow) {
  FrameWindowHandle handle;
  FRAMEWINDOW_CONFIG config = {};
  config.nTimeSlotsMax = 8;
  ASSERT_EQ(fdk_sacenc_frameWindow_Init_for_test(handle.get(), &config),
            SACENC_OK);

  INT tr_pos[MAX_NUM_PARAMS] = {0, 12};
  FRAMINGINFO framing_info = {};
  FRAMEWIN_LIST frame_list = {};
  std::array<FIXP_WIN, 24> window0 = {};
  std::array<FIXP_WIN, 24> window1 = {};
  FIXP_WIN* windows[MAX_NUM_PARAMS] = {window0.data(), window1.data()};

  ASSERT_EQ(fdk_sacenc_frameWindow_GetWindow_for_test(
                handle.get(), tr_pos, 8, &framing_info, windows, &frame_list, 0),
            SACENC_OK);

  EXPECT_EQ(frame_list.n, 1);
  EXPECT_EQ(frame_list.dat[0].slot, 0);
  EXPECT_EQ(frame_list.dat[0].hold, FW_INTP);
  EXPECT_EQ(framing_info.numParamSets, 1);
  EXPECT_EQ(framing_info.bsFramingType, 1);
  EXPECT_EQ(framing_info.bsParamSlots[0], 0);
  for (int i = 0; i < 12; ++i) {
    EXPECT_EQ(window0[i], kWinMax);
  }
  for (int i = 12; i < 16; ++i) {
    EXPECT_EQ(window0[i], FIXP_WIN(0));
  }
}

TEST(SacencFrameWindowGetWindowTest,
     FrameKeepCanEitherZeroOrPreserveTheLeadingHistoryBlock) {
  FrameWindowHandle handle;
  FRAMEWINDOW_CONFIG config = {};
  config.nTimeSlotsMax = 8;
  config.bFrameKeep = 1;
  ASSERT_EQ(fdk_sacenc_frameWindow_Init_for_test(handle.get(), &config),
            SACENC_OK);

  INT tr_pos[MAX_NUM_PARAMS] = {-1, 12};
  FRAMINGINFO framing_info = {};
  FRAMEWIN_LIST frame_list = {};
  std::array<FIXP_WIN, 24> avoid_keep_window = {};
  std::array<FIXP_WIN, 24> scratch_window = {};
  FIXP_WIN* avoid_keep_windows[MAX_NUM_PARAMS] = {avoid_keep_window.data(),
                                                  scratch_window.data()};

  ASSERT_EQ(fdk_sacenc_frameWindow_GetWindow_for_test(handle.get(), tr_pos, 8,
                                                      &framing_info,
                                                      avoid_keep_windows,
                                                      &frame_list, 1),
            SACENC_OK);

  for (int i = 0; i < 8; ++i) {
    EXPECT_EQ(avoid_keep_window[i], FIXP_WIN(0));
    EXPECT_EQ(avoid_keep_window[8 + i], kWinMax);
  }
  for (int i = 16; i < 20; ++i) {
    EXPECT_EQ(avoid_keep_window[i], kWinMax);
  }
  for (int i = 20; i < 24; ++i) {
    EXPECT_EQ(avoid_keep_window[i], FIXP_WIN(0));
  }

  std::array<FIXP_WIN, 24> keep_window = {};
  FIXP_WIN* keep_windows[MAX_NUM_PARAMS] = {keep_window.data(),
                                            scratch_window.data()};

  ASSERT_EQ(fdk_sacenc_frameWindow_GetWindow_for_test(handle.get(), tr_pos, 8,
                                                      &framing_info, keep_windows,
                                                      &frame_list, 0),
            SACENC_OK);

  for (int i = 0; i < 20; ++i) {
    EXPECT_EQ(keep_window[i], kWinMax);
  }
  for (int i = 20; i < 24; ++i) {
    EXPECT_EQ(keep_window[i], FIXP_WIN(0));
  }
}

TEST(SacencAnalysisWindowingTest, RejectsNullArguments) {
  EXPECT_EQ(fdk_sacenc_analysisWindowing_for_test(2, 0, nullptr, nullptr, nullptr,
                                                  1, FW_CHANGE_DIM),
            SACENC_INVALID_HANDLE);
}

TEST(SacencAnalysisWindowingTest,
     ChangeDimAndLeaveDimRespectWindowGainAndCopyFastPath) {
  std::array<FIXP_WIN, 3> window = {
      FIXP_WIN(0), kWinMax, FX_DBL2FX_WIN(FL2FXCONST_DBL(0.5f))};
  const std::array<std::array<FIXP_DPK, 2>, 3> input = {{
      {MakeDpk(FL2FXCONST_DBL(0.125f), FL2FXCONST_DBL(0.25f)),
       MakeDpk(FL2FXCONST_DBL(0.0625f), FL2FXCONST_DBL(-0.125f))},
      {MakeDpk(FL2FXCONST_DBL(0.5f), FL2FXCONST_DBL(-0.25f)),
       MakeDpk(FL2FXCONST_DBL(-0.125f), FL2FXCONST_DBL(0.375f))},
      {MakeDpk(FL2FXCONST_DBL(0.25f), FL2FXCONST_DBL(0.125f)),
       MakeDpk(FL2FXCONST_DBL(-0.5f), FL2FXCONST_DBL(0.25f))},
  }};
  const FIXP_DPK* input_rows[] = {input[0].data(), input[1].data(),
                                  input[2].data()};

  std::array<std::array<FIXP_DPK, 3>, 2> changed_output = {};
  FIXP_DPK* changed_output_rows[] = {changed_output[0].data(),
                                     changed_output[1].data()};
  ASSERT_EQ(fdk_sacenc_analysisWindowing_for_test(
                3, 1, window.data(), input_rows, changed_output_rows, 2,
                FW_CHANGE_DIM),
            SACENC_OK);
  EXPECT_EQ(changed_output[0][1].v.re, input[1][0].v.re);
  EXPECT_EQ(changed_output[0][1].v.im, input[1][0].v.im);
  EXPECT_EQ(changed_output[1][1].v.re, input[1][1].v.re);
  EXPECT_EQ(changed_output[1][1].v.im, input[1][1].v.im);
  EXPECT_EQ(changed_output[0][2].v.re, fMult(window[2], input[2][0].v.re));
  EXPECT_EQ(changed_output[0][2].v.im, fMult(window[2], input[2][0].v.im));
  EXPECT_EQ(changed_output[1][2].v.re, fMult(window[2], input[2][1].v.re));
  EXPECT_EQ(changed_output[1][2].v.im, fMult(window[2], input[2][1].v.im));

  std::array<std::array<FIXP_DPK, 2>, 3> kept_output = {};
  FIXP_DPK* kept_output_rows[] = {kept_output[0].data(), kept_output[1].data(),
                                  kept_output[2].data()};
  ASSERT_EQ(fdk_sacenc_analysisWindowing_for_test(
                3, 1, window.data(), input_rows, kept_output_rows, 2,
                FW_LEAVE_DIM),
            SACENC_OK);
  EXPECT_EQ(kept_output[1][0].v.re, input[1][0].v.re);
  EXPECT_EQ(kept_output[1][0].v.im, input[1][0].v.im);
  EXPECT_EQ(kept_output[1][1].v.re, input[1][1].v.re);
  EXPECT_EQ(kept_output[1][1].v.im, input[1][1].v.im);
  EXPECT_EQ(kept_output[2][0].v.re, fMult(window[2], input[2][0].v.re));
  EXPECT_EQ(kept_output[2][0].v.im, fMult(window[2], input[2][0].v.im));
  EXPECT_EQ(kept_output[2][1].v.re, fMult(window[2], input[2][1].v.re));
  EXPECT_EQ(kept_output[2][1].v.im, fMult(window[2], input[2][1].v.im));
}

}  // namespace
