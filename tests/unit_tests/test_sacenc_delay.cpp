#include <gtest/gtest.h>

#include "sacenc_delay.h"

namespace {

class DelayHandle {
 public:
  DelayHandle() { EXPECT_EQ(fdk_sacenc_delay_Open(&handle_), SACENC_OK); }

  ~DelayHandle() {
    if (handle_ != nullptr) {
      EXPECT_EQ(fdk_sacenc_delay_Close(&handle_), SACENC_OK);
    }
  }

  HANDLE_DELAY get() const { return handle_; }

 private:
  HANDLE_DELAY handle_ = nullptr;
};

}  // namespace

TEST(SacencDelayTest, OpenAndCloseValidateNullPointers) {
  HANDLE_DELAY handle = nullptr;

  EXPECT_EQ(fdk_sacenc_delay_Open(nullptr), SACENC_INVALID_HANDLE);
  EXPECT_EQ(fdk_sacenc_delay_Close(nullptr), SACENC_INVALID_HANDLE);

  ASSERT_EQ(fdk_sacenc_delay_Open(&handle), SACENC_OK);
  ASSERT_NE(handle, nullptr);
  EXPECT_EQ(fdk_sacenc_delay_Close(&handle), SACENC_OK);
  EXPECT_EQ(handle, nullptr);

  EXPECT_EQ(fdk_sacenc_delay_Close(&handle), SACENC_OK);
}

TEST(SacencDelayTest, InitAndSubCalculateRejectNullHandle) {
  EXPECT_EQ(fdk_sacenc_delay_Init(nullptr, 64, 128, 32, 400),
            SACENC_INVALID_HANDLE);
  EXPECT_EQ(fdk_sacenc_delay_SubCalulateBufferDelays(nullptr),
            SACENC_INVALID_HANDLE);
}

TEST(SacencDelayTest, DmxAlignSetterRejectsUnsupportedValues) {
  DelayHandle delay;

  ASSERT_NE(delay.get(), nullptr);

  EXPECT_EQ(fdk_sacenc_delay_SetDmxAlign(delay.get(), 1), SACENC_OK);
  EXPECT_EQ(fdk_sacenc_delay_SetDmxAlign(delay.get(), 2),
            SACENC_INVALID_CONFIG);
}

TEST(SacencDelayTest, TimeDomainDownmixSetterRejectsNegativeValues) {
  DelayHandle delay;

  ASSERT_NE(delay.get(), nullptr);

  EXPECT_EQ(fdk_sacenc_delay_SetTimeDomDmx(delay.get(), 0), SACENC_OK);
  EXPECT_EQ(fdk_sacenc_delay_SetTimeDomDmx(delay.get(), -1),
            SACENC_INVALID_CONFIG);
}

TEST(SacencDelayTest, DynamicOutputAlignmentSetterRejectsUnsupportedValues) {
  DelayHandle delay;

  ASSERT_NE(delay.get(), nullptr);

  EXPECT_EQ(fdk_sacenc_delay_SetSacTimeAlignmentDynamicOut(delay.get(), 1),
            SACENC_OK);
  EXPECT_EQ(fdk_sacenc_delay_SetSacTimeAlignmentDynamicOut(delay.get(), 3),
            SACENC_INVALID_CONFIG);
}

TEST(SacencDelayTest, NsacTimeAlignmentSetterRejectsValuesBelowLowerBound) {
  DelayHandle delay;

  ASSERT_NE(delay.get(), nullptr);

  EXPECT_EQ(fdk_sacenc_delay_SetNSacTimeAlignment(delay.get(), 32767),
            SACENC_OK);
  EXPECT_EQ(fdk_sacenc_delay_SetNSacTimeAlignment(delay.get(), -32769),
            SACENC_INVALID_CONFIG);
}

TEST(SacencDelayTest, MinimizeDelaySetterRejectsUnsupportedValues) {
  DelayHandle delay;

  ASSERT_NE(delay.get(), nullptr);

  EXPECT_EQ(fdk_sacenc_delay_SetMinimizeDelay(delay.get(), 1), SACENC_OK);
  EXPECT_EQ(fdk_sacenc_delay_SetMinimizeDelay(delay.get(), 7),
            SACENC_INVALID_CONFIG);
}

TEST(SacencDelayTest,
     CalculatesBuffersForQmfDownmixPathWithDynamicAlignmentDisabled) {
  DelayHandle delay;

  ASSERT_EQ(fdk_sacenc_delay_Init(delay.get(), 64, 128, 32, 400), SACENC_OK);
  ASSERT_EQ(fdk_sacenc_delay_SetTimeDomDmx(delay.get(), 0), SACENC_OK);
  ASSERT_EQ(fdk_sacenc_delay_SetDmxAlign(delay.get(), 1), SACENC_OK);
  ASSERT_EQ(fdk_sacenc_delay_SetSacTimeAlignmentDynamicOut(delay.get(), 0),
            SACENC_OK);
  ASSERT_EQ(fdk_sacenc_delay_SetNSacTimeAlignment(delay.get(), 16), SACENC_OK);

  ASSERT_EQ(fdk_sacenc_delay_SubCalulateBufferDelays(delay.get()), SACENC_OK);

  EXPECT_EQ(fdk_sacenc_delay_GetOutputAudioBufferDelay(delay.get()), 96);
  EXPECT_EQ(fdk_sacenc_delay_GetSurroundAnalysisBufferDelay(delay.get()), 0);
  EXPECT_EQ(fdk_sacenc_delay_GetArbDmxAnalysisBufferDelay(delay.get()), 0);
  EXPECT_EQ(fdk_sacenc_delay_GetBitstreamFrameBufferSize(delay.get()), 1);
  EXPECT_EQ(fdk_sacenc_delay_GetDmxAlignBufferDelay(delay.get()), 64);
  EXPECT_EQ(fdk_sacenc_delay_GetDiscardOutFrames(delay.get()), 4);
  EXPECT_EQ(fdk_sacenc_delay_GetInfoDmxDelay(delay.get()), 416);
  EXPECT_EQ(fdk_sacenc_delay_GetInfoCodecDelay(delay.get()), 720);
  EXPECT_EQ(fdk_sacenc_delay_GetInfoDecoderDelay(delay.get()), 0);
}

TEST(SacencDelayTest,
     CalculatesBuffersForTimeDomainDownmixPathWithDynamicAlignmentReset) {
  DelayHandle delay;

  ASSERT_EQ(fdk_sacenc_delay_Init(delay.get(), 64, 128, 256, 0), SACENC_OK);
  ASSERT_EQ(fdk_sacenc_delay_SetTimeDomDmx(delay.get(), 1), SACENC_OK);
  ASSERT_EQ(fdk_sacenc_delay_SetDmxAlign(delay.get(), 1), SACENC_OK);
  ASSERT_EQ(fdk_sacenc_delay_SetMinimizeDelay(delay.get(), 1), SACENC_OK);
  ASSERT_EQ(fdk_sacenc_delay_SetNSacTimeAlignment(delay.get(), 32), SACENC_OK);
  ASSERT_EQ(fdk_sacenc_delay_SetSacTimeAlignmentDynamicOut(delay.get(), 1),
            SACENC_OK);

  ASSERT_EQ(fdk_sacenc_delay_SubCalulateBufferDelays(delay.get()), SACENC_OK);

  EXPECT_EQ(fdk_sacenc_delay_GetOutputAudioBufferDelay(delay.get()), 0);
  EXPECT_EQ(fdk_sacenc_delay_GetSurroundAnalysisBufferDelay(delay.get()), 64);
  EXPECT_EQ(fdk_sacenc_delay_GetArbDmxAnalysisBufferDelay(delay.get()), 64);
  EXPECT_EQ(fdk_sacenc_delay_GetBitstreamFrameBufferSize(delay.get()), 2);
  EXPECT_EQ(fdk_sacenc_delay_GetDmxAlignBufferDelay(delay.get()), 0);
  EXPECT_EQ(fdk_sacenc_delay_GetDiscardOutFrames(delay.get()), 2);
  EXPECT_EQ(fdk_sacenc_delay_GetInfoDmxDelay(delay.get()), 0);
  EXPECT_EQ(fdk_sacenc_delay_GetInfoCodecDelay(delay.get()), 512);
  EXPECT_EQ(fdk_sacenc_delay_GetInfoDecoderDelay(delay.get()), 256);
}

TEST(SacencDelayTest,
     CalculatesBitstreamAndNonAlignedBuffersForQmfDownmixFallbackPath) {
  DelayHandle delay;

  ASSERT_EQ(fdk_sacenc_delay_Init(delay.get(), 64, 128, 32, 0), SACENC_OK);
  ASSERT_EQ(fdk_sacenc_delay_SetTimeDomDmx(delay.get(), 0), SACENC_OK);
  ASSERT_EQ(fdk_sacenc_delay_SetDmxAlign(delay.get(), 0), SACENC_OK);
  ASSERT_EQ(fdk_sacenc_delay_SetSacTimeAlignmentDynamicOut(delay.get(), 0),
            SACENC_OK);
  ASSERT_EQ(fdk_sacenc_delay_SetNSacTimeAlignment(delay.get(), 16), SACENC_OK);

  ASSERT_EQ(fdk_sacenc_delay_SubCalulateBufferDelays(delay.get()), SACENC_OK);

  EXPECT_GT(fdk_sacenc_delay_GetOutputAudioBufferDelay(delay.get()), 0);
  EXPECT_GT(fdk_sacenc_delay_GetBitstreamFrameBufferSize(delay.get()), 1);
  EXPECT_EQ(fdk_sacenc_delay_GetDmxAlignBufferDelay(delay.get()), 0);
  EXPECT_EQ(fdk_sacenc_delay_GetDiscardOutFrames(delay.get()), 0);
}

TEST(SacencDelayTest,
     CalculatesNegativeArbitraryDownmixDifferenceAndNonMinimizedPaddingPath) {
  DelayHandle delay;

  ASSERT_EQ(fdk_sacenc_delay_Init(delay.get(), 64, 128, 256, 0), SACENC_OK);
  ASSERT_EQ(fdk_sacenc_delay_SetTimeDomDmx(delay.get(), 1), SACENC_OK);
  ASSERT_EQ(fdk_sacenc_delay_SetDmxAlign(delay.get(), 0), SACENC_OK);
  ASSERT_EQ(fdk_sacenc_delay_SetMinimizeDelay(delay.get(), 0), SACENC_OK);
  ASSERT_EQ(fdk_sacenc_delay_SetNSacTimeAlignment(delay.get(), -64), SACENC_OK);
  ASSERT_EQ(fdk_sacenc_delay_SetSacTimeAlignmentDynamicOut(delay.get(), 0),
            SACENC_OK);

  ASSERT_EQ(fdk_sacenc_delay_SubCalulateBufferDelays(delay.get()), SACENC_OK);

  EXPECT_EQ(fdk_sacenc_delay_GetArbDmxAnalysisBufferDelay(delay.get()), 0);
  EXPECT_EQ(fdk_sacenc_delay_GetSurroundAnalysisBufferDelay(delay.get()), 0);
  EXPECT_EQ(fdk_sacenc_delay_GetOutputAudioBufferDelay(delay.get()), 0);
  EXPECT_GT(fdk_sacenc_delay_GetBitstreamFrameBufferSize(delay.get()), 1);
  EXPECT_EQ(fdk_sacenc_delay_GetDmxAlignBufferDelay(delay.get()), 0);
  EXPECT_EQ(fdk_sacenc_delay_GetDiscardOutFrames(delay.get()), 0);
}

TEST(SacencDelayTest,
     CalculatesPositiveSurroundDifferenceAndPassThroughDominatedPath) {
  DelayHandle delay;

  ASSERT_EQ(fdk_sacenc_delay_Init(delay.get(), 64, 128, 2048, 0), SACENC_OK);
  ASSERT_EQ(fdk_sacenc_delay_SetTimeDomDmx(delay.get(), 1), SACENC_OK);
  ASSERT_EQ(fdk_sacenc_delay_SetDmxAlign(delay.get(), 1), SACENC_OK);
  ASSERT_EQ(fdk_sacenc_delay_SetMinimizeDelay(delay.get(), 1), SACENC_OK);
  ASSERT_EQ(fdk_sacenc_delay_SetNSacTimeAlignment(delay.get(), 0), SACENC_OK);
  ASSERT_EQ(fdk_sacenc_delay_SetSacTimeAlignmentDynamicOut(delay.get(), 0),
            SACENC_OK);

  ASSERT_EQ(fdk_sacenc_delay_SubCalulateBufferDelays(delay.get()), SACENC_OK);

  EXPECT_GT(fdk_sacenc_delay_GetSurroundAnalysisBufferDelay(delay.get()), 0);
  EXPECT_EQ(fdk_sacenc_delay_GetArbDmxAnalysisBufferDelay(delay.get()), 64);
  EXPECT_EQ(fdk_sacenc_delay_GetOutputAudioBufferDelay(delay.get()), 0);
  EXPECT_GT(fdk_sacenc_delay_GetBitstreamFrameBufferSize(delay.get()), 1);
  EXPECT_GT(fdk_sacenc_delay_GetDiscardOutFrames(delay.get()), 0);
}
