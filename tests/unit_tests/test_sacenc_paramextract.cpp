#include <gtest/gtest.h>

#include "sacenc_paramextract.h"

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
