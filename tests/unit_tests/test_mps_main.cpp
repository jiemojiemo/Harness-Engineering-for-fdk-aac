#include <array>

#include <gtest/gtest.h>

#include "mps_main.h"

namespace {

class MpsEncoderHandle {
 public:
  MpsEncoderHandle() { EXPECT_EQ(FDK_MpegsEnc_Open(&handle_), MPS_ENCODER_OK); }

  ~MpsEncoderHandle() {
    if (handle_ != nullptr) {
      EXPECT_EQ(FDK_MpegsEnc_Close(&handle_), MPS_ENCODER_OK);
    }
  }

  HANDLE_MPS_ENCODER get() const { return handle_; }

 private:
  HANDLE_MPS_ENCODER handle_ = nullptr;
};

}  // namespace

TEST(MpsEncoderLifecycleTest, OpenRejectsNullDestination) {
  EXPECT_EQ(FDK_MpegsEnc_Open(nullptr), MPS_ENCODER_INVALID_HANDLE);
}

TEST(MpsEncoderLifecycleTest, OpenAndCloseClearHandle) {
  HANDLE_MPS_ENCODER handle = nullptr;

  ASSERT_EQ(FDK_MpegsEnc_Open(&handle), MPS_ENCODER_OK);
  ASSERT_NE(handle, nullptr);

  EXPECT_EQ(FDK_MpegsEnc_Close(&handle), MPS_ENCODER_OK);
  EXPECT_EQ(handle, nullptr);
}

TEST(MpsEncoderLifecycleTest, CloseRejectsNullDestination) {
  EXPECT_EQ(FDK_MpegsEnc_Close(nullptr), MPS_ENCODER_INVALID_HANDLE);
}

TEST(MpsEncoderLifecycleTest, CloseAcceptsEmptyHandle) {
  HANDLE_MPS_ENCODER handle = nullptr;

  EXPECT_EQ(FDK_MpegsEnc_Close(&handle), MPS_ENCODER_OK);
}

TEST(MpsEncoderBitrateTest, ReturnsMinusOneForUnsupportedConfig) {
  EXPECT_EQ(FDK_MpegsEnc_GetClosestBitRate(AOT_AAC_LC, MODE_212, 48000, 0,
                                           64000),
            -1);
}

TEST(MpsEncoderBitrateTest, ClampsBelowMinimumForEldTimeInterface) {
  EXPECT_EQ(FDK_MpegsEnc_GetClosestBitRate(AOT_ER_AAC_ELD, MODE_212, 16000, 0,
                                           12000),
            16000);
}

TEST(MpsEncoderBitrateTest, ClampsAboveMaximumForEldTimeInterface) {
  EXPECT_EQ(FDK_MpegsEnc_GetClosestBitRate(AOT_ER_AAC_ELD, MODE_212, 48000, 0,
                                           256000),
            192000);
}

TEST(MpsEncoderBitrateTest, PreservesSupportedEldTimeInterfaceBitrate) {
  EXPECT_EQ(FDK_MpegsEnc_GetClosestBitRate(AOT_ER_AAC_ELD, MODE_212, 44100, 0,
                                           64000),
            64000);
}

TEST(MpsEncoderBitrateTest, ClampsDownsampledSbrConfig) {
  EXPECT_EQ(FDK_MpegsEnc_GetClosestBitRate(AOT_ER_AAC_ELD, MODE_212, 22050, 1,
                                           12000),
            18000);
}

TEST(MpsEncoderBitrateTest, ClampsDualRateSbrConfig) {
  EXPECT_EQ(FDK_MpegsEnc_GetClosestBitRate(AOT_ER_AAC_ELD, MODE_212, 44100, 2,
                                           128000),
            64000);
}

TEST(MpsEncoderInitTest, RejectsNullHandle) {
  EXPECT_EQ(FDK_MpegsEnc_Init(nullptr, AOT_ER_AAC_ELD, 16000, 16000, 0, 512,
                              512, 0),
            MPS_ENCODER_INVALID_HANDLE);
}

TEST(MpsEncoderInitTest, RejectsDownsampledSbrWithHighSamplingRate) {
  MpsEncoderHandle encoder;

  ASSERT_NE(encoder.get(), nullptr);
  EXPECT_EQ(FDK_MpegsEnc_Init(encoder.get(), AOT_ER_AAC_ELD, 32000, 20000, 1,
                              512, 512, 0),
            MPS_ENCODER_INIT_ERROR);
}

TEST(MpsEncoderInitTest, RejectsDualRateSbrWithLowSamplingRate) {
  MpsEncoderHandle encoder;

  ASSERT_NE(encoder.get(), nullptr);
  EXPECT_EQ(FDK_MpegsEnc_Init(encoder.get(), AOT_ER_AAC_ELD, 16000, 18000, 2,
                              512, 512, 0),
            MPS_ENCODER_INIT_ERROR);
}

TEST(MpsEncoderInitTest, RejectsFrameLengthThatDoesNotFitQmfBands) {
  MpsEncoderHandle encoder;

  ASSERT_NE(encoder.get(), nullptr);
  EXPECT_EQ(FDK_MpegsEnc_Init(encoder.get(), AOT_ER_AAC_ELD, 16000, 16000, 0,
                              500, 512, 0),
            MPS_ENCODER_INIT_ERROR);
}

TEST(MpsEncoderInitTest, RejectsUnsupportedBitrate) {
  MpsEncoderHandle encoder;

  ASSERT_NE(encoder.get(), nullptr);
  EXPECT_EQ(FDK_MpegsEnc_Init(encoder.get(), AOT_ER_AAC_ELD, 16000, 15999, 0,
                              512, 512, 0),
            MPS_ENCODER_INIT_ERROR);
}

TEST(MpsEncoderInitTest, RejectsMinimalEldTimeInterfaceConfig) {
  MpsEncoderHandle encoder;

  ASSERT_NE(encoder.get(), nullptr);
  EXPECT_EQ(FDK_MpegsEnc_Init(encoder.get(), AOT_ER_AAC_ELD, 16000, 16000, 0,
                              512, 512, 0),
            MPS_ENCODER_INIT_ERROR);
}

TEST(MpsEncoderProcessTest, RejectsNullHandle) {
  std::array<INT_PCM, 4> samples = {};
  AACENC_EXT_PAYLOAD payload = {};

  EXPECT_EQ(FDK_MpegsEnc_Process(nullptr, samples.data(),
                                 static_cast<INT>(samples.size()), &payload),
            MPS_ENCODER_INVALID_HANDLE);
}

TEST(MpsEncoderConfigTest, WriteSpatialSpecificConfigReturnsZeroForNullHandle) {
  EXPECT_EQ(FDK_MpegsEnc_WriteSpatialSpecificConfig(nullptr, nullptr), 0);
}

TEST(MpsEncoderDelayTest, GetDelayReturnsZeroForNullHandle) {
  EXPECT_EQ(FDK_MpegsEnc_GetDelay(nullptr), 0);
}

TEST(MpsEncoderDelayTest, GetDecDelayReturnsZeroForNullHandle) {
  EXPECT_EQ(FDK_MpegsEnc_GetDecDelay(nullptr), 0);
}

TEST(MpsEncoderLibInfoTest, RejectsNullInfo) {
  EXPECT_EQ(FDK_MpegsEnc_GetLibInfo(nullptr), MPS_ENCODER_INVALID_HANDLE);
}

TEST(MpsEncoderLibInfoTest, RejectsFullInfoTable) {
  std::array<LIB_INFO, FDK_MODULE_LAST> info = {};
  for (auto &entry : info) {
    entry.module_id = FDK_MPSENC;
  }

  EXPECT_EQ(FDK_MpegsEnc_GetLibInfo(info.data()), MPS_ENCODER_INIT_ERROR);
}

TEST(MpsEncoderLibInfoTest, WritesToolsAndMpsEncoderInfoIntoFreeSlots) {
  std::array<LIB_INFO, FDK_MODULE_LAST> info = {};
  info[0].module_id = FDK_AACENC;
  info[1].module_id = FDK_NONE;

  ASSERT_EQ(FDK_MpegsEnc_GetLibInfo(info.data()), MPS_ENCODER_OK);
  EXPECT_EQ(info[0].module_id, FDK_AACENC);
  EXPECT_EQ(info[1].module_id, FDK_TOOLS);
  EXPECT_EQ(info[2].module_id, FDK_MPSENC);
  EXPECT_STREQ(info[2].title, "MPEG Surround Encoder");
}
