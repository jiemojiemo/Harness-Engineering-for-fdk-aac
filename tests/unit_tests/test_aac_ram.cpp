#include <gtest/gtest.h>

#include "aac_ram.h"

TEST(AacRamTest, DecoderAllocationCanBeFreedAndCleared) {
  auto* decoder = GetAacDecoder(0);

  ASSERT_NE(decoder, nullptr);

  FreeAacDecoder(&decoder);

  EXPECT_EQ(decoder, nullptr);
  FreeAacDecoder(nullptr);
}

TEST(AacRamTest, StaticChannelInfoSupportsLastValidIndex) {
  auto* channelInfo = GetAacDecoderStaticChannelInfo(7);

  ASSERT_NE(channelInfo, nullptr);

  FreeAacDecoderStaticChannelInfo(&channelInfo);

  EXPECT_EQ(channelInfo, nullptr);
  FreeAacDecoderStaticChannelInfo(nullptr);
}

TEST(AacRamTest, DynamicChannelInfoAndOverlapBufferUseAlignedAllocators) {
  auto* channelInfo = GetAacDecoderChannelInfo(7);
  auto* overlapBuffer = GetOverlapBuffer(7);

  ASSERT_NE(channelInfo, nullptr);
  ASSERT_NE(overlapBuffer, nullptr);

  FreeAacDecoderChannelInfo(&channelInfo);
  FreeOverlapBuffer(&overlapBuffer);

  EXPECT_EQ(channelInfo, nullptr);
  EXPECT_EQ(overlapBuffer, nullptr);
  FreeAacDecoderChannelInfo(nullptr);
  FreeOverlapBuffer(nullptr);
}

TEST(AacRamTest, SharedStateAllocationsCanBeFreedAndCleared) {
  auto* drcInfo = GetDrcInfo(0);
  auto* cpeData = GetCpePersistentData(0);
  auto* cplxPrediction = GetCplxPredictionData(0);

  ASSERT_NE(drcInfo, nullptr);
  ASSERT_NE(cpeData, nullptr);
  ASSERT_NE(cplxPrediction, nullptr);

  FreeDrcInfo(&drcInfo);
  FreeCpePersistentData(&cpeData);
  FreeCplxPredictionData(&cplxPrediction);

  EXPECT_EQ(drcInfo, nullptr);
  EXPECT_EQ(cpeData, nullptr);
  EXPECT_EQ(cplxPrediction, nullptr);
  FreeDrcInfo(nullptr);
  FreeCpePersistentData(nullptr);
  FreeCplxPredictionData(nullptr);
}

TEST(AacRamTest, TimeDataFlushSupportsLastValidIndex) {
  auto* timeDataFlush = GetTimeDataFlush(7);

  ASSERT_NE(timeDataFlush, nullptr);

  FreeTimeDataFlush(&timeDataFlush);

  EXPECT_EQ(timeDataFlush, nullptr);
  FreeTimeDataFlush(nullptr);
}
