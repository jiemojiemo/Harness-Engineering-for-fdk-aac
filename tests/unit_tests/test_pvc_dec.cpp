#include <algorithm>
#include <array>

#include <gtest/gtest.h>

#include "../../libSBRdec/src/pvc_dec.h"

namespace {

constexpr size_t kQmfBands = 64;

template <size_t Slots>
struct QmfSlotBuffer {
  std::array<std::array<FIXP_DBL, kQmfBands>, Slots> real = {};
  std::array<std::array<FIXP_DBL, kQmfBands>, Slots> imag = {};
  std::array<FIXP_DBL*, Slots> realPtrs = {};
  std::array<FIXP_DBL*, Slots> imagPtrs = {};

  QmfSlotBuffer() {
    for (size_t slot = 0; slot < Slots; ++slot) {
      realPtrs[slot] = real[slot].data();
      imagPtrs[slot] = imag[slot].data();
    }
  }
};

std::array<UCHAR, PVC_NTIMESLOT> MakeIds(UCHAR value0, UCHAR value1 = 0,
                                         UCHAR value2 = 0) {
  std::array<UCHAR, PVC_NTIMESLOT> ids = {};
  ids[0] = value0;
  ids[1] = value1;
  ids[2] = value2;
  return ids;
}

}  // namespace

TEST(PvcInitFrameTest, ReturnsImmediatelyForLegacyMode) {
  PVC_STATIC_DATA state = {};
  PVC_DYNAMIC_DATA frame = {};
  const auto ids = MakeIds(0);

  ASSERT_EQ(pvcInitFrame(&state, &frame, 0, 16, 2, 8, 3, ids.data()), 0);
  EXPECT_EQ(frame.pvc_mode, 0);
  EXPECT_EQ(frame.kx, 8);
  EXPECT_EQ(frame.RATE, 2);
}

TEST(PvcInitFrameTest, RejectsUnsupportedMode) {
  PVC_STATIC_DATA state = {};
  PVC_DYNAMIC_DATA frame = {};
  const auto ids = MakeIds(0);

  EXPECT_EQ(pvcInitFrame(&state, &frame, 3, 16, 2, 8, 0, ids.data()), 1);
}

TEST(PvcInitFrameTest, RejectsUnsupportedSmoothingLength) {
  PVC_STATIC_DATA state = {};
  PVC_DYNAMIC_DATA frame = {};
  const auto ids = MakeIds(0);

  EXPECT_EQ(pvcInitFrame(&state, &frame, 1, 5, 2, 8, 0, ids.data()), 1);
}

TEST(PvcInitFrameTest, ConfiguresModeOneTablesAndResetsHistoryAfterLegacyFrame) {
  PVC_STATIC_DATA state = {};
  PVC_DYNAMIC_DATA frame = {};
  const auto ids = MakeIds(0);

  ASSERT_EQ(pvcInitFrame(&state, &frame, 1, 16, 2, 8, 3, ids.data()), 0);
  EXPECT_EQ(frame.nbHigh, PVC_NBHIGH_MODE1);
  EXPECT_EQ(frame.pvcBorder0, 3);
  EXPECT_EQ(frame.pastEsgSlotsAvail, 0);
  EXPECT_EQ(frame.sg_offset_low[0], -4);
  EXPECT_EQ(frame.sg_offset_low[1], 0);
  EXPECT_EQ(frame.sg_offset_low[2], 4);
  EXPECT_EQ(frame.sg_offset_low[3], 8);
  EXPECT_EQ(frame.sg_offset_high_kx[0], 0);
  EXPECT_EQ(frame.sg_offset_high_kx[1], 4);
  EXPECT_EQ(frame.sg_offset_high_kx[PVC_NBHIGH_MODE1], 32);
}

TEST(PvcInitFrameTest, RestoresPastSlotsForMatchingPreviousModeAndKx) {
  PVC_STATIC_DATA state = {};
  PVC_DYNAMIC_DATA frame = {};
  const auto ids = MakeIds(0);
  state.pvc_mode_last = 2;
  state.kx_last = 12;
  state.pvcBorder0 = 5;

  ASSERT_EQ(pvcInitFrame(&state, &frame, 2, 4, 4, 12, 7, ids.data()), 0);
  EXPECT_EQ(frame.nbHigh, PVC_NBHIGH_MODE2);
  EXPECT_EQ(frame.pastEsgSlotsAvail, PVC_NS_MAX - 5);
  EXPECT_EQ(frame.sg_offset_low[0], 6);
  EXPECT_EQ(frame.sg_offset_low[3], 12);
  EXPECT_EQ(frame.sg_offset_high_kx[1], 3);
  EXPECT_EQ(frame.sg_offset_high_kx[PVC_NBHIGH_MODE2], 18);
}

TEST(PvcDecodeTimeSlotTest, ProducesPredictionForSilentInputAndAdvancesHistory) {
  PVC_STATIC_DATA state = {};
  PVC_DYNAMIC_DATA frame = {};
  const auto ids = MakeIds(0);
  QmfSlotBuffer<2> qmf;
  std::array<FIXP_DBL, PVC_NBHIGH_MAX> predicted = {};
  int predictedExp = 0;

  ASSERT_EQ(pvcInitFrame(&state, &frame, 1, 4, 2, 8, 0, ids.data()), 0);

  pvcDecodeTimeSlot(&state, &frame, qmf.realPtrs.data(), qmf.imagPtrs.data(), 0,
                    0, 0, predicted.data(), &predictedExp);

  EXPECT_EQ(state.Esg_slot_index, 1);
  EXPECT_EQ(frame.pastEsgSlotsAvail, 1);
  EXPECT_NE(predicted[0], 0);
  EXPECT_GE(predictedExp, 0);
}

TEST(PvcDecodeTimeSlotTest, SelectsAllPredictionTablesFromPvcIdThresholds) {
  PVC_STATIC_DATA state = {};
  PVC_DYNAMIC_DATA frame = {};
  const auto ids = MakeIds(0, 17, 68);
  QmfSlotBuffer<2> qmf;

  for (int band = 0; band < 12; ++band) {
    qmf.real[0][band] = FL2FXCONST_DBL(0.25f);
    qmf.real[1][band] = FL2FXCONST_DBL(0.125f);
  }

  ASSERT_EQ(pvcInitFrame(&state, &frame, 1, 4, 2, 8, 0, ids.data()), 0);

  std::array<FIXP_DBL, PVC_NBHIGH_MAX> predicted0 = {};
  std::array<FIXP_DBL, PVC_NBHIGH_MAX> predicted1 = {};
  std::array<FIXP_DBL, PVC_NBHIGH_MAX> predicted2 = {};
  int exp0 = 0;
  int exp1 = 0;
  int exp2 = 0;

  pvcDecodeTimeSlot(&state, &frame, qmf.realPtrs.data(), qmf.imagPtrs.data(), 0,
                    0, 0, predicted0.data(), &exp0);
  pvcDecodeTimeSlot(&state, &frame, qmf.realPtrs.data(), qmf.imagPtrs.data(), 0,
                    0, 1, predicted1.data(), &exp1);
  pvcDecodeTimeSlot(&state, &frame, qmf.realPtrs.data(), qmf.imagPtrs.data(), 0,
                    0, 2, predicted2.data(), &exp2);

  EXPECT_NE(predicted0[0], predicted1[0]);
  EXPECT_NE(predicted1[0], predicted2[0]);
  EXPECT_GE(exp0, 0);
  EXPECT_GE(exp1, 0);
  EXPECT_GE(exp2, 0);
}

TEST(PvcDecodeFrameTest, ProcessesSlotsStartingAtPvcBorder) {
  PVC_STATIC_DATA state = {};
  PVC_DYNAMIC_DATA frame = {};
  const auto ids = MakeIds(0);
  QmfSlotBuffer<PVC_NTIMESLOT * 2> qmf;

  ASSERT_EQ(pvcInitFrame(&state, &frame, 1, 4, 2, 8, 2, ids.data()), 0);

  pvcDecodeFrame(&state, &frame, qmf.realPtrs.data(), qmf.imagPtrs.data(), 4, 1,
                 2);

  EXPECT_EQ(frame.predEsg_exp[0], 0);
  EXPECT_EQ(frame.predEsg_exp[1], 0);
  EXPECT_NE(frame.predEsg[2][0], 0);
  EXPECT_NE(frame.predEsg[PVC_NTIMESLOT - 1][0], 0);
}

TEST(PvcEndFrameTest, StoresMaximumExponentAcrossDecodedSlots) {
  PVC_STATIC_DATA state = {};
  PVC_DYNAMIC_DATA frame = {};
  frame.pvc_mode = 1;
  frame.kx = 9;
  frame.pvcBorder0 = 3;
  frame.predEsg_exp[2] = 5;
  frame.predEsg_exp[3] = 2;
  frame.predEsg_exp[4] = 7;
  frame.predEsg_exp[5] = 4;

  pvcEndFrame(&state, &frame);

  EXPECT_EQ(state.pvc_mode_last, 1);
  EXPECT_EQ(state.kx_last, 9);
  EXPECT_EQ(frame.predEsg_expMax, 7);
}

TEST(PvcEndFrameTest, LeavesPredictedExponentMaximumUntouchedForLegacyMode) {
  PVC_STATIC_DATA state = {};
  PVC_DYNAMIC_DATA frame = {};
  frame.pvc_mode = 0;
  frame.kx = 6;
  frame.predEsg_expMax = 11;

  pvcEndFrame(&state, &frame);

  EXPECT_EQ(state.pvc_mode_last, 0);
  EXPECT_EQ(state.kx_last, 6);
  EXPECT_EQ(frame.predEsg_expMax, 11);
}

TEST(PvcExpandPredEsgTest, RepeatsGroupedEnergiesAcrossRequestedBands) {
  PVC_DYNAMIC_DATA frame = {};
  frame.nbHigh = 2;
  frame.sg_offset_high_kx[0] = 0;
  frame.sg_offset_high_kx[1] = 2;
  frame.sg_offset_high_kx[2] = 5;
  frame.predEsg[1][0] = 100;
  frame.predEsg[1][1] = 200;
  frame.predEsg_exp[1] = 3;
  std::array<FIXP_DBL, 7> output = {};
  std::array<SCHAR, 7> outputExp = {};

  expandPredEsg(&frame, 1, output.size(), output.data(), outputExp.data());

  EXPECT_EQ(output[0], 100);
  EXPECT_EQ(output[1], 100);
  EXPECT_EQ(output[2], 200);
  EXPECT_EQ(output[6], 200);
  EXPECT_EQ(outputExp[0], 3);
  EXPECT_EQ(outputExp[6], 3);
}
