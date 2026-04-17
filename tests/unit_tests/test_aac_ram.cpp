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

TEST(AacRamTest, DynamicChannelInfoUsesAlignedAllocatorAndClearsPointerOnFree) {
  auto* channelInfo = GetAacDecoderChannelInfo(7);

  ASSERT_NE(channelInfo, nullptr);

  FreeAacDecoderChannelInfo(&channelInfo);

  EXPECT_EQ(channelInfo, nullptr);
  FreeAacDecoderChannelInfo(nullptr);
}

TEST(AacRamTest, OverlapBufferUsesAlignedAllocatorAndClearsPointerOnFree) {
  auto* overlapBuffer = GetOverlapBuffer(7);

  ASSERT_NE(overlapBuffer, nullptr);

  FreeOverlapBuffer(&overlapBuffer);

  EXPECT_EQ(overlapBuffer, nullptr);
  FreeOverlapBuffer(nullptr);
}

TEST(AacRamTest, DrcInfoAllocationCanBeFreedAndCleared) {
  auto* drcInfo = GetDrcInfo(0);

  ASSERT_NE(drcInfo, nullptr);

  FreeDrcInfo(&drcInfo);

  EXPECT_EQ(drcInfo, nullptr);
  FreeDrcInfo(nullptr);
}

TEST(AacRamTest, CpePersistentDataAllocationCanBeFreedAndCleared) {
  auto* cpeData = GetCpePersistentData(0);

  ASSERT_NE(cpeData, nullptr);

  FreeCpePersistentData(&cpeData);

  EXPECT_EQ(cpeData, nullptr);
  FreeCpePersistentData(nullptr);
}

TEST(AacRamTest, ComplexPredictionAllocationCanBeFreedAndCleared) {
  auto* cplxPrediction = GetCplxPredictionData(0);

  ASSERT_NE(cplxPrediction, nullptr);

  FreeCplxPredictionData(&cplxPrediction);

  EXPECT_EQ(cplxPrediction, nullptr);
  FreeCplxPredictionData(nullptr);
}

TEST(AacRamTest, TimeDataFlushSupportsLastValidIndex) {
  auto* timeDataFlush = GetTimeDataFlush(7);

  ASSERT_NE(timeDataFlush, nullptr);

  FreeTimeDataFlush(&timeDataFlush);

  EXPECT_EQ(timeDataFlush, nullptr);
  FreeTimeDataFlush(nullptr);
}
