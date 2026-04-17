#include <gtest/gtest.h>

#include "tp_data.h"

TEST(TpDataTest, ReturnsSamplingRateIndexForKnownCoreRate) {
  EXPECT_EQ(getSamplingRateIndex(44100, 4), 4);
}

TEST(TpDataTest, ReturnsSamplingRateIndexForExtendedRateWithinBitWidth) {
  EXPECT_EQ(getSamplingRateIndex(57600, 5), 15);
}

TEST(TpDataTest, ReturnsEscapeIndexWhenSamplingRateIsUnknown) {
  EXPECT_EQ(getSamplingRateIndex(12345, 4), 15);
}

TEST(TpDataTest, ReturnsDirectChannelCountForOneToSix) {
  EXPECT_EQ(getNumberOfTotalChannels(1), 1);
  EXPECT_EQ(getNumberOfTotalChannels(2), 2);
  EXPECT_EQ(getNumberOfTotalChannels(3), 3);
  EXPECT_EQ(getNumberOfTotalChannels(4), 4);
  EXPECT_EQ(getNumberOfTotalChannels(5), 5);
  EXPECT_EQ(getNumberOfTotalChannels(6), 6);
}

TEST(TpDataTest, ReturnsEightChannelsForMappedConfigurations) {
  EXPECT_EQ(getNumberOfTotalChannels(7), 8);
  EXPECT_EQ(getNumberOfTotalChannels(12), 8);
  EXPECT_EQ(getNumberOfTotalChannels(14), 8);
}

TEST(TpDataTest, ReturnsSevenChannelsForConfigurationEleven) {
  EXPECT_EQ(getNumberOfTotalChannels(11), 7);
}

TEST(TpDataTest, ReturnsTwentyFourChannelsForConfigurationThirteen) {
  EXPECT_EQ(getNumberOfTotalChannels(13), 24);
}

TEST(TpDataTest, ReturnsZeroForUnsupportedChannelConfiguration) {
  EXPECT_EQ(getNumberOfTotalChannels(0), 0);
  EXPECT_EQ(getNumberOfTotalChannels(15), 0);
}

TEST(TpDataTest, ReturnsEffectiveChannelCountFromLookupTable) {
  EXPECT_EQ(getNumberOfEffectiveChannels(0), 0);
  EXPECT_EQ(getNumberOfEffectiveChannels(6), 5);
  EXPECT_EQ(getNumberOfEffectiveChannels(7), 7);
  EXPECT_EQ(getNumberOfEffectiveChannels(11), 6);
  EXPECT_EQ(getNumberOfEffectiveChannels(13), 22);
  EXPECT_EQ(getNumberOfEffectiveChannels(14), 7);
}
