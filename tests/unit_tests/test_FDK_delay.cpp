#include <gtest/gtest.h>

#include "FDK_delay.h"

TEST(FDKDelayCreateTest, InitializesZeroDelayWithoutDelayLine) {
  FDK_SignalDelay delay = {};

  EXPECT_EQ(FDK_Delay_Create(&delay, 0, 2), 0);

  EXPECT_EQ(delay.delay_line, nullptr);
  EXPECT_EQ(delay.delay, 0);
  EXPECT_EQ(delay.num_channels, 2);

  FDK_Delay_Destroy(&delay);
}

TEST(FDKDelayApplyTest, LeavesBufferUnchangedForZeroDelay) {
  FDK_SignalDelay delay = {};
  PCM_DEC buffer[] = {1, 2, 3};

  ASSERT_EQ(FDK_Delay_Create(&delay, 0, 1), 0);

  FDK_Delay_Apply(&delay, buffer, 3, 0);

  EXPECT_EQ(buffer[0], 1);
  EXPECT_EQ(buffer[1], 2);
  EXPECT_EQ(buffer[2], 3);

  FDK_Delay_Destroy(&delay);
}

TEST(FDKDelayApplyTest, DelaysFrameWhenFrameLengthCoversDelay) {
  FDK_SignalDelay delay = {};
  PCM_DEC buffer[] = {1, 2, 3, 4};

  ASSERT_EQ(FDK_Delay_Create(&delay, 2, 1), 0);

  FDK_Delay_Apply(&delay, buffer, 4, 0);

  EXPECT_EQ(buffer[0], 0);
  EXPECT_EQ(buffer[1], 0);
  EXPECT_EQ(buffer[2], 1);
  EXPECT_EQ(buffer[3], 2);

  FDK_Delay_Destroy(&delay);
}

TEST(FDKDelayApplyTest, CarriesDelayLineAcrossShortFrames) {
  FDK_SignalDelay delay = {};
  PCM_DEC first[] = {11, 12};
  PCM_DEC second[] = {21, 22};
  PCM_DEC third[] = {31, 32};

  ASSERT_EQ(FDK_Delay_Create(&delay, 4, 1), 0);

  FDK_Delay_Apply(&delay, first, 2, 0);
  FDK_Delay_Apply(&delay, second, 2, 0);
  FDK_Delay_Apply(&delay, third, 2, 0);

  EXPECT_EQ(first[0], 0);
  EXPECT_EQ(first[1], 0);
  EXPECT_EQ(second[0], 0);
  EXPECT_EQ(second[1], 0);
  EXPECT_EQ(third[0], 11);
  EXPECT_EQ(third[1], 12);

  FDK_Delay_Destroy(&delay);
}

TEST(FDKDelayDestroyTest, ResetsStateAfterDestroyingDelayLine) {
  FDK_SignalDelay delay = {};

  ASSERT_EQ(FDK_Delay_Create(&delay, 2, 1), 0);

  FDK_Delay_Destroy(&delay);

  EXPECT_EQ(delay.delay_line, nullptr);
  EXPECT_EQ(delay.delay, 0);
  EXPECT_EQ(delay.num_channels, 0);
}
