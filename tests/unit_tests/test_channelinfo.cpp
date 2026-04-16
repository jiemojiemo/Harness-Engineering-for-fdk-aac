#include <gtest/gtest.h>

#include "channelinfo.h"

TEST(ChannelInfoAccessorsTest, ReturnStoredWindowMetadata) {
  CIcsInfo info = {};
  info.Valid = 1;
  info.WindowShape = SHAPE_KBD;
  info.WindowSequence = BLOCK_START;
  info.WindowGroups = 2;
  info.WindowGroupLength[0] = 3;
  info.MaxSfBands = 9;
  info.TotalSfBands = 12;

  EXPECT_EQ(IsValid(&info), 1);
  EXPECT_EQ(GetWindowShape(&info), SHAPE_KBD);
  EXPECT_EQ(GetWindowSequence(&info), BLOCK_START);
  EXPECT_EQ(GetWindowGroups(&info), 2);
  EXPECT_EQ(GetWindowGroupLength(&info, 0), 3);
  EXPECT_EQ(GetWindowGroupLengthTable(&info), info.WindowGroupLength);
  EXPECT_EQ(GetScaleFactorBandsTransmitted(&info), 9);
  EXPECT_EQ(GetScaleFactorBandsTotal(&info), 12);
}

TEST(ChannelInfoAccessorsTest, ReturnMaximumTransmittedScaleFactorBands) {
  CIcsInfo first = {};
  CIcsInfo second = {};
  first.MaxSfBands = 7;
  second.MaxSfBands = 11;

  EXPECT_EQ(GetScaleMaxFactorBandsTransmitted(&first, &second), 11);
}

TEST(ChannelInfoAccessorsTest, SelectLongBlockScaleFactorBandMetadata) {
  const SHORT longOffsets[] = {0, 4, 8};
  const SHORT shortOffsets[] = {0, 2, 4};
  SamplingRateInfo samplingRateInfo = {};
  samplingRateInfo.ScaleFactorBands_Long = longOffsets;
  samplingRateInfo.ScaleFactorBands_Short = shortOffsets;
  samplingRateInfo.NumberOfScaleFactorBands_Long = 2;
  samplingRateInfo.NumberOfScaleFactorBands_Short = 3;
  CIcsInfo info = {};
  info.WindowSequence = BLOCK_LONG;

  EXPECT_TRUE(IsLongBlock(&info));
  EXPECT_EQ(GetScaleFactorBandOffsets(&info, &samplingRateInfo), longOffsets);
  EXPECT_EQ(GetNumberOfScaleFactorBands(&info, &samplingRateInfo), 2);
  EXPECT_EQ(GetWindowsPerFrame(&info), 1);
  EXPECT_EQ(GetMaximumTnsBands(&info, 3), tns_max_bands_tbl[3][0]);
}

TEST(ChannelInfoAccessorsTest, SelectShortBlockScaleFactorBandMetadata) {
  const SHORT longOffsets[] = {0, 4, 8};
  const SHORT shortOffsets[] = {0, 2, 4};
  SamplingRateInfo samplingRateInfo = {};
  samplingRateInfo.ScaleFactorBands_Long = longOffsets;
  samplingRateInfo.ScaleFactorBands_Short = shortOffsets;
  samplingRateInfo.NumberOfScaleFactorBands_Long = 2;
  samplingRateInfo.NumberOfScaleFactorBands_Short = 3;
  CIcsInfo info = {};
  info.WindowSequence = BLOCK_SHORT;

  EXPECT_FALSE(IsLongBlock(&info));
  EXPECT_EQ(GetScaleFactorBandOffsets(&info, &samplingRateInfo), shortOffsets);
  EXPECT_EQ(GetNumberOfScaleFactorBands(&info, &samplingRateInfo), 3);
  EXPECT_EQ(GetWindowsPerFrame(&info), 8);
  EXPECT_EQ(GetMaximumTnsBands(&info, 3), tns_max_bands_tbl[3][1]);
}
