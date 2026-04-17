#include <array>

#include <gtest/gtest.h>

#include "block_switch.h"

namespace {

BLOCK_SWITCHING_CONTROL MakeBlockSwitchingControl(bool isLowDelay) {
  BLOCK_SWITCHING_CONTROL control;
  FDKaacEnc_InitBlockSwitching(&control, isLowDelay ? 1 : 0);
  return control;
}

std::array<INT_PCM, 1024> MakeSignalWithActiveWindow(int activeWindow,
                                                     INT_PCM sample) {
  std::array<INT_PCM, 1024> signal = {};
  constexpr int kWindowLength = 1024 / TRANS_FAC;
  const int start = activeWindow * kWindowLength;
  for (int i = 0; i < kWindowLength; ++i) {
    signal[start + i] = ((i & 1) == 0) ? sample : static_cast<INT_PCM>(-sample);
  }
  return signal;
}

void SetGrouping(BLOCK_SWITCHING_CONTROL* control, int noOfGroups,
                 int g0, int g1, int g2, int g3) {
  control->noOfGroups = noOfGroups;
  control->groupLen[0] = g0;
  control->groupLen[1] = g1;
  control->groupLen[2] = g2;
  control->groupLen[3] = g3;
}

}  // namespace

TEST(FDKaacEncInitBlockSwitchingTest, ConfiguresLcAndLdDefaults) {
  const auto lc = MakeBlockSwitchingControl(false);
  const auto ld = MakeBlockSwitchingControl(true);

  EXPECT_EQ(lc.nBlockSwitchWindows, 8u);
  EXPECT_EQ(lc.allowShortFrames, 1);
  EXPECT_EQ(lc.allowLookAhead, 1);
  EXPECT_EQ(lc.noOfGroups, MAX_NO_OF_GROUPS);
  EXPECT_EQ(lc.lastWindowSequence, LONG_WINDOW);
  EXPECT_EQ(lc.windowShape, KBD_WINDOW);

  EXPECT_EQ(ld.nBlockSwitchWindows, 4u);
  EXPECT_EQ(ld.allowShortFrames, 0);
  EXPECT_EQ(ld.allowLookAhead, 0);
  EXPECT_EQ(ld.noOfGroups, MAX_NO_OF_GROUPS);
  EXPECT_EQ(ld.lastWindowSequence, LONG_WINDOW);
  EXPECT_EQ(ld.windowShape, SINE_WINDOW);
}

TEST(FDKaacEncBlockSwitchingTest, ForcesLongSineWindowForLfeChannel) {
  auto control = MakeBlockSwitchingControl(false);
  control.lastWindowSequence = SHORT_WINDOW;
  control.windowShape = KBD_WINDOW;
  control.noOfGroups = MAX_NO_OF_GROUPS;
  control.groupLen[0] = 3;

  const std::array<INT_PCM, 1024> signal = {};

  EXPECT_EQ(FDKaacEnc_BlockSwitching(&control, 1024, 1, signal.data()), 0);
  EXPECT_EQ(control.lastWindowSequence, LONG_WINDOW);
  EXPECT_EQ(control.windowShape, SINE_WINDOW);
  EXPECT_EQ(control.noOfGroups, 1);
  EXPECT_EQ(control.groupLen[0], 1);
}

TEST(FDKaacEncBlockSwitchingTest, KeepsLongWindowForSilentLongFrame) {
  auto control = MakeBlockSwitchingControl(false);
  const std::array<INT_PCM, 1024> signal = {};

  EXPECT_EQ(FDKaacEnc_BlockSwitching(&control, 1024, 0, signal.data()), 0);
  EXPECT_EQ(control.attack, FALSE);
  EXPECT_EQ(control.lastattack, 0);
  EXPECT_EQ(control.lastWindowSequence, LONG_WINDOW);
  EXPECT_EQ(control.windowShape, KBD_WINDOW);
  EXPECT_EQ(control.noOfGroups, MAX_NO_OF_GROUPS);
  EXPECT_EQ(control.groupLen[0], 1);
  EXPECT_EQ(control.groupLen[1], 3);
  EXPECT_EQ(control.groupLen[2], 3);
  EXPECT_EQ(control.groupLen[3], 1);
  EXPECT_EQ(control.maxWindowNrg, static_cast<FIXP_DBL>(0));
}

TEST(FDKaacEncBlockSwitchingTest, DetectsAttackAndTransitionsToStartWindow) {
  auto control = MakeBlockSwitchingControl(false);
  const auto signal = MakeSignalWithActiveWindow(3, 32767);

  EXPECT_EQ(FDKaacEnc_BlockSwitching(&control, 1024, 0, signal.data()), 0);
  EXPECT_EQ(control.attack, TRUE);
  EXPECT_EQ(control.lastWindowSequence, START_WINDOW);
  EXPECT_EQ(control.windowShape, SINE_WINDOW);
  EXPECT_GE(control.attackIndex, 0);
  EXPECT_LT(control.attackIndex, TRANS_FAC);
}

TEST(FDKaacEncBlockSwitchingTest, RepeatsAttackAcrossFrameBorderWhenLastWindowDominates) {
  auto control = MakeBlockSwitchingControl(false);
  control.attack = TRUE;
  control.attackIndex = TRANS_FAC - 1;
  control.windowNrg[1][TRANS_FAC - 1] = 1234;
  control.windowNrgF[1][TRANS_FAC - 1] = static_cast<FIXP_DBL>(1u << 29);
  const std::array<INT_PCM, 1024> signal = {};

  EXPECT_EQ(FDKaacEnc_BlockSwitching(&control, 1024, 0, signal.data()), 0);
  EXPECT_EQ(control.lastattack, TRUE);
  EXPECT_EQ(control.lastAttackIndex, TRANS_FAC - 1);
  EXPECT_EQ(control.attack, TRUE);
  EXPECT_EQ(control.attackIndex, 0);
  EXPECT_EQ(control.lastWindowSequence, START_WINDOW);
  EXPECT_EQ(control.maxWindowNrg, 1234);
}

TEST(FDKaacEncBlockSwitchingTest, UsesLowDelayTransitionTableWithoutShortFrames) {
  auto control = MakeBlockSwitchingControl(true);
  const std::array<INT_PCM, 1024> signal = {};

  EXPECT_EQ(FDKaacEnc_BlockSwitching(&control, 1024, 0, signal.data()), 0);
  EXPECT_EQ(control.attack, FALSE);
  EXPECT_EQ(control.lastWindowSequence, LONG_WINDOW);
  EXPECT_EQ(control.windowShape, SINE_WINDOW);
}

TEST(FDKaacEncSyncBlockSwitchingTest, RejectsMixedShortAndLowOverlapWindows) {
  auto left = MakeBlockSwitchingControl(false);
  auto right = MakeBlockSwitchingControl(true);
  left.lastWindowSequence = SHORT_WINDOW;
  right.lastWindowSequence = _LOWOV_WINDOW;

  EXPECT_EQ(FDKaacEnc_SyncBlockSwitching(&left, &right, 2, TRUE), -1);
}

TEST(FDKaacEncSyncBlockSwitchingTest, SynchronizesLongBlocksToSingleGroup) {
  auto left = MakeBlockSwitchingControl(false);
  auto right = MakeBlockSwitchingControl(false);
  left.lastWindowSequence = LONG_WINDOW;
  right.lastWindowSequence = STOP_WINDOW;
  SetGrouping(&left, MAX_NO_OF_GROUPS, 1, 1, 1, 1);
  SetGrouping(&right, MAX_NO_OF_GROUPS, 2, 2, 2, 2);

  EXPECT_EQ(FDKaacEnc_SyncBlockSwitching(&left, &right, 2, TRUE), 0);
  EXPECT_EQ(left.lastWindowSequence, STOP_WINDOW);
  EXPECT_EQ(right.lastWindowSequence, STOP_WINDOW);
  EXPECT_EQ(left.windowShape, KBD_WINDOW);
  EXPECT_EQ(right.windowShape, KBD_WINDOW);
  EXPECT_EQ(left.noOfGroups, 1);
  EXPECT_EQ(right.noOfGroups, 1);
  EXPECT_EQ(left.groupLen[0], 1);
  EXPECT_EQ(right.groupLen[0], 1);
  EXPECT_EQ(left.groupLen[1], 0);
  EXPECT_EQ(right.groupLen[1], 0);
}

TEST(FDKaacEncSyncBlockSwitchingTest, CopiesGroupingFromHigherEnergyShortChannel) {
  auto left = MakeBlockSwitchingControl(false);
  auto right = MakeBlockSwitchingControl(false);
  left.lastWindowSequence = SHORT_WINDOW;
  right.lastWindowSequence = SHORT_WINDOW;
  left.maxWindowNrg = 200;
  right.maxWindowNrg = 100;
  SetGrouping(&left, 4, 1, 2, 3, 2);
  SetGrouping(&right, 4, 3, 1, 1, 3);

  EXPECT_EQ(FDKaacEnc_SyncBlockSwitching(&left, &right, 2, TRUE), 0);
  EXPECT_EQ(left.lastWindowSequence, SHORT_WINDOW);
  EXPECT_EQ(right.lastWindowSequence, SHORT_WINDOW);
  EXPECT_EQ(right.noOfGroups, left.noOfGroups);
  EXPECT_EQ(right.groupLen[0], left.groupLen[0]);
  EXPECT_EQ(right.groupLen[1], left.groupLen[1]);
  EXPECT_EQ(right.groupLen[2], left.groupLen[2]);
  EXPECT_EQ(right.groupLen[3], left.groupLen[3]);
}

TEST(FDKaacEncSyncBlockSwitchingTest, ClearsGroupingForLongChannelsWithoutCommonWindow) {
  auto left = MakeBlockSwitchingControl(false);
  auto right = MakeBlockSwitchingControl(false);
  left.lastWindowSequence = LONG_WINDOW;
  right.lastWindowSequence = SHORT_WINDOW;
  SetGrouping(&left, 4, 3, 3, 1, 1);
  SetGrouping(&right, 4, 1, 1, 3, 3);

  EXPECT_EQ(FDKaacEnc_SyncBlockSwitching(&left, &right, 2, FALSE), 0);
  EXPECT_EQ(left.noOfGroups, 1);
  EXPECT_EQ(left.groupLen[0], 1);
  EXPECT_EQ(left.groupLen[1], 0);
  EXPECT_EQ(left.groupLen[2], 0);
  EXPECT_EQ(left.groupLen[3], 0);
  EXPECT_EQ(right.noOfGroups, 4);
  EXPECT_EQ(right.groupLen[0], 1);
  EXPECT_EQ(right.groupLen[1], 1);
  EXPECT_EQ(right.groupLen[2], 3);
  EXPECT_EQ(right.groupLen[3], 3);
}

TEST(FDKaacEncSyncBlockSwitchingTest, ClearsGroupingForMonoLongBlocks) {
  auto control = MakeBlockSwitchingControl(false);
  control.lastWindowSequence = LONG_WINDOW;
  SetGrouping(&control, 4, 2, 2, 2, 2);

  EXPECT_EQ(FDKaacEnc_SyncBlockSwitching(&control, &control, 1, FALSE), 0);
  EXPECT_EQ(control.noOfGroups, 1);
  EXPECT_EQ(control.groupLen[0], 1);
  EXPECT_EQ(control.groupLen[1], 0);
  EXPECT_EQ(control.groupLen[2], 0);
  EXPECT_EQ(control.groupLen[3], 0);
}

TEST(FDKaacEncSyncBlockSwitchingTest, ConvertsLowDelayWindowSequencesToLolShape) {
  auto left = MakeBlockSwitchingControl(true);
  auto right = MakeBlockSwitchingControl(true);
  left.lastWindowSequence = START_WINDOW;
  right.lastWindowSequence = _LOWOV_WINDOW;

  EXPECT_EQ(FDKaacEnc_SyncBlockSwitching(&left, &right, 2, FALSE), 0);
  EXPECT_EQ(left.lastWindowSequence, LONG_WINDOW);
  EXPECT_EQ(right.lastWindowSequence, LONG_WINDOW);
  EXPECT_EQ(left.windowShape, LOL_WINDOW);
  EXPECT_EQ(right.windowShape, LOL_WINDOW);
}
