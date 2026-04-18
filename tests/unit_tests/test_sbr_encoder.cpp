#include <array>
#include <cstring>

#include <gtest/gtest.h>

#include "sbr.h"
#include "sbr_encoder.h"

INT FDKsbrEnc_Downsample(HANDLE_SBR_ENCODER hSbrEncoder, INT_PCM *samples,
                         UINT samplesBufSize, UINT numChannels,
                         UINT *sbrDataBits, UCHAR *sbrData, int clearOutput);

namespace {

struct StackSbrEncoder {
  SBR_ENCODER encoder = {};
  SBR_ELEMENT elements[2] = {};

  StackSbrEncoder() {
    encoder.noElements = 2;
    encoder.nChannels = 1;
    encoder.sbrElement[0] = &elements[0];
    encoder.sbrElement[1] = &elements[1];
  }
};

}  // namespace

TEST(SbrEncoderLimitBitRateTest, RejectsParametricStereoWithTwoCoreChannels) {
  EXPECT_EQ(sbrEncoder_LimitBitRate(24000, 2, 24000, AOT_PS), 0U);
}

TEST(SbrEncoderLimitBitRateTest, PreservesBitrateInsideSbrTuningRange) {
  EXPECT_EQ(sbrEncoder_LimitBitRate(32000, 1, 24000, AOT_AAC_LC), 32000U);
  EXPECT_EQ(sbrEncoder_LimitBitRate(200000, 1, 24000, AOT_AAC_LC), 200000U);
}

TEST(SbrEncoderLimitBitRateTest, RaisesTooLowBitrateToClosestSbrRange) {
  const UINT lowClosest =
      sbrEncoder_LimitBitRate(1, 1, 24000, AOT_AAC_LC);

  EXPECT_GT(lowClosest, 1U);
}

TEST(SbrEncoderLimitBitRateTest, ReturnsZeroWhenNoTuningEntryMatchesRate) {
  EXPECT_EQ(sbrEncoder_LimitBitRate(32000, 1, 12345, AOT_AAC_LC), 0U);
}

TEST(SbrEncoderSendHeaderTest, RejectsNullEncoder) {
  EXPECT_EQ(sbrEncoder_SendHeader(nullptr), -1);
}

TEST(SbrEncoderSendHeaderTest, ResetsEachRegularElementHeaderCounter) {
  StackSbrEncoder harness;

  harness.elements[0].sbrBitstreamData.NrSendHeaderData = 4;
  harness.elements[1].sbrBitstreamData.NrSendHeaderData = 6;
  harness.elements[0].sbrBitstreamData.CountSendHeaderData = 3;
  harness.elements[1].sbrBitstreamData.CountSendHeaderData = 5;

  ASSERT_EQ(sbrEncoder_SendHeader(&harness.encoder), 0);
  EXPECT_EQ(harness.elements[0].sbrBitstreamData.CountSendHeaderData, 0);
  EXPECT_EQ(harness.elements[1].sbrBitstreamData.CountSendHeaderData, 0);
}

TEST(SbrEncoderSendHeaderTest, PrimesParametricStereoHeaderOneFrameEarly) {
  StackSbrEncoder harness;

  harness.encoder.noElements = 1;
  harness.elements[0].elInfo.fParametricStereo = 1;
  harness.elements[0].sbrBitstreamData.NrSendHeaderData = 5;

  ASSERT_EQ(sbrEncoder_SendHeader(&harness.encoder), 0);
  EXPECT_EQ(harness.elements[0].sbrBitstreamData.CountSendHeaderData, 4);
}

TEST(SbrEncoderContainsHeaderTest, ReportsHeaderPresentForNullEncoderFallback) {
  EXPECT_EQ(sbrEncoder_ContainsHeader(nullptr), 1);
}

TEST(SbrEncoderContainsHeaderTest, AggregatesHeaderDelayAcrossElements) {
  StackSbrEncoder harness;

  harness.encoder.noElements = 2;
  harness.elements[0].sbrBitstreamData.HeaderActiveDelay = 1;
  harness.elements[1].sbrBitstreamData.HeaderActiveDelay = 0;
  EXPECT_EQ(sbrEncoder_ContainsHeader(&harness.encoder), 0);

  harness.elements[1].sbrBitstreamData.HeaderActiveDelay = 1;
  EXPECT_EQ(sbrEncoder_ContainsHeader(&harness.encoder), 1);
}

TEST(SbrEncoderGetHeaderDelayTest, RejectsNullEncoder) {
  EXPECT_EQ(sbrEncoder_GetHeaderDelay(nullptr), -1);
}

TEST(SbrEncoderGetHeaderDelayTest, ReturnsBitstreamDelayForRegularSbr) {
  StackSbrEncoder harness;

  harness.encoder.nBitstrDelay = 2;
  harness.elements[0].elInfo.fParametricStereo = 0;

  EXPECT_EQ(sbrEncoder_GetHeaderDelay(&harness.encoder), 2);
}

TEST(SbrEncoderGetHeaderDelayTest, AddsPsHeaderLookahead) {
  StackSbrEncoder harness;

  harness.encoder.nBitstrDelay = 2;
  harness.encoder.noElements = 1;
  harness.elements[0].elInfo.fParametricStereo = 1;

  EXPECT_EQ(sbrEncoder_GetHeaderDelay(&harness.encoder), 3);
}

TEST(SbrEncoderGetBsDelayTest, ReturnsBitstreamDelayOrError) {
  StackSbrEncoder harness;

  harness.encoder.nBitstrDelay = 2;

  EXPECT_EQ(sbrEncoder_GetBsDelay(nullptr), -1);
  EXPECT_EQ(sbrEncoder_GetBsDelay(&harness.encoder), 2);
}

TEST(SbrEncoderSapPrepareTest, RejectsNullEncoder) {
  EXPECT_EQ(sbrEncoder_SAPPrepare(nullptr), -1);
}

TEST(SbrEncoderSapPrepareTest, MarksEachElementRightBorderFixed) {
  StackSbrEncoder harness;

  ASSERT_EQ(sbrEncoder_SAPPrepare(&harness.encoder), 0);
  EXPECT_EQ(harness.elements[0].sbrBitstreamData.rightBorderFIX, 1);
  EXPECT_EQ(harness.elements[1].sbrBitstreamData.rightBorderFIX, 1);
}

TEST(SbrEncoderGetEstimateBitrateTest, ReturnsZeroForNullEncoder) {
  EXPECT_EQ(sbrEncoder_GetEstimateBitrate(nullptr), 0);
}

TEST(SbrEncoderGetEstimateBitrateTest, ReturnsStoredEstimate) {
  StackSbrEncoder harness;

  harness.encoder.estimateBitrate = 1234;

  EXPECT_EQ(sbrEncoder_GetEstimateBitrate(&harness.encoder), 1234);
}

TEST(SbrEncoderGetInputDataDelayTest, ReturnsErrorForNullEncoder) {
  EXPECT_EQ(sbrEncoder_GetInputDataDelay(nullptr), -1);
}

TEST(SbrEncoderGetInputDataDelayTest, ReturnsStoredDelay) {
  StackSbrEncoder harness;

  harness.encoder.inputDataDelay = 77;

  EXPECT_EQ(sbrEncoder_GetInputDataDelay(&harness.encoder), 77);
}

TEST(SbrEncoderGetSbrDecDelayTest, ReturnsErrorForNullEncoder) {
  EXPECT_EQ(sbrEncoder_GetSbrDecDelay(nullptr), -1);
}

TEST(SbrEncoderGetSbrDecDelayTest, ReturnsStoredDecoderDelay) {
  StackSbrEncoder harness;

  harness.encoder.sbrDecDelay = 321;

  EXPECT_EQ(sbrEncoder_GetSbrDecDelay(&harness.encoder), 321);
}

TEST(SbrEncoderIsSingleRatePossibleTest, DisablesSingleRateForPsOnly) {
  EXPECT_EQ(sbrEncoder_IsSingleRatePossible(AOT_PS), 0U);
  EXPECT_EQ(sbrEncoder_IsSingleRatePossible(AOT_AAC_LC), 1U);
}

TEST(SbrEncoderGetInBufferSizeTest, ScalesWithChannelCount) {
  EXPECT_GT(sbrEncoder_GetInBufferSize(2), sbrEncoder_GetInBufferSize(1));
}

TEST(SbrEncoderLibInfoTest, ValidatesDestinationAndWritesFirstFreeSlot) {
  EXPECT_EQ(sbrEncoder_GetLibInfo(nullptr), -1);

  std::array<LIB_INFO, FDK_MODULE_LAST> fullInfo = {};
  for (auto &entry : fullInfo) {
    entry.module_id = FDK_SBRENC;
  }
  EXPECT_EQ(sbrEncoder_GetLibInfo(fullInfo.data()), -1);

  std::array<LIB_INFO, FDK_MODULE_LAST> info = {};
  info[0].module_id = FDK_AACENC;
  info[1].module_id = FDK_NONE;

  ASSERT_EQ(sbrEncoder_GetLibInfo(info.data()), 0);
  EXPECT_EQ(info[0].module_id, FDK_AACENC);
  EXPECT_EQ(info[1].module_id, FDK_SBRENC);
  EXPECT_STREQ(info[1].title, "SBR Encoder");
  EXPECT_NE(info[1].flags & CAPF_SBR_HQ, 0);
  EXPECT_NE(info[1].flags & CAPF_SBR_PS_MPEG, 0);
}

TEST(FDKsbrEncDownsampleTest, UsesMemmoveForOverlappingSingleRateShift) {
  StackSbrEncoder harness;
  harness.encoder.downSampleFactor = 1;
  harness.encoder.frameSize = 4;
  UINT sbrDataBits = 0;
  UCHAR sbrData[MAX_PAYLOAD_SIZE] = {};

  INT_PCM overlapSamples[8] = {0, 1, 2, 3, 4, 5, 6, 7};
  harness.encoder.bufferOffset = 2;
  EXPECT_EQ(FDKsbrEnc_Downsample(&harness.encoder, overlapSamples, 8, 1,
                                 &sbrDataBits, sbrData, 0),
            0);
  EXPECT_EQ(overlapSamples[0], 2);
  EXPECT_EQ(overlapSamples[3], 5);
}

TEST(FDKsbrEncDownsampleTest, UsesMemcpyForNonOverlappingSingleRateShift) {
  StackSbrEncoder harness;
  harness.encoder.downSampleFactor = 1;
  harness.encoder.frameSize = 4;
  UINT sbrDataBits = 0;
  UCHAR sbrData[MAX_PAYLOAD_SIZE] = {};

  INT_PCM copySamples[10] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
  harness.encoder.bufferOffset = 5;
  EXPECT_EQ(FDKsbrEnc_Downsample(&harness.encoder, copySamples, 10, 1,
                                 &sbrDataBits, sbrData, 0),
            0);
  EXPECT_EQ(copySamples[0], 5);
  EXPECT_EQ(copySamples[3], 8);
}

TEST(SbrEncoderUpdateBuffersTest, MovesDelayedDownsampledData) {
  StackSbrEncoder harness;
  INT_PCM timeBuffer[12] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};

  harness.encoder.nChannels = 1;
  harness.encoder.downsampledOffset = 2;
  harness.encoder.downmixSize = 4;
  ASSERT_EQ(sbrEncoder_UpdateBuffers(&harness.encoder, timeBuffer, 12), 0);
  EXPECT_EQ(timeBuffer[0], 4);
  EXPECT_EQ(timeBuffer[1], 5);
}

TEST(SbrEncoderUpdateBuffersTest, MovesDelayedInputData) {
  StackSbrEncoder harness;

  INT_PCM delayedInput[12] = {10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21};
  harness.encoder.nChannels = 1;
  harness.encoder.downsampledOffset = 0;
  harness.encoder.frameSize = 3;
  harness.encoder.bufferOffset = 2;

  ASSERT_EQ(sbrEncoder_UpdateBuffers(&harness.encoder, delayedInput, 12), 0);
  EXPECT_EQ(delayedInput[0], 13);
  EXPECT_EQ(delayedInput[1], 14);
}

TEST(SbrEncoderUpdateBuffersTest, ShiftsPayloadDelayLineFrames) {
  StackSbrEncoder harness;
  INT_PCM delayedInput[12] = {};

  harness.encoder.noElements = 1;
  harness.encoder.nChannels = 1;
  harness.encoder.nBitstrDelay = 2;
  harness.elements[0].payloadDelayLine[0][0] = 1;
  harness.elements[0].payloadDelayLine[1][0] = 2;
  harness.elements[0].payloadDelayLine[2][0] = 3;
  harness.elements[0].payloadDelayLineSize[0] = 10;
  harness.elements[0].payloadDelayLineSize[1] = 20;
  harness.elements[0].payloadDelayLineSize[2] = 30;

  ASSERT_EQ(sbrEncoder_UpdateBuffers(&harness.encoder, delayedInput, 12), 0);
  EXPECT_EQ(harness.elements[0].payloadDelayLine[0][0], 2);
  EXPECT_EQ(harness.elements[0].payloadDelayLine[1][0], 3);
  EXPECT_EQ(harness.elements[0].payloadDelayLineSize[0], 20U);
  EXPECT_EQ(harness.elements[0].payloadDelayLineSize[1], 30U);
}
