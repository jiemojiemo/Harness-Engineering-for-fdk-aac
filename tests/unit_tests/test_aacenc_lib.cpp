#include <array>

#include <gtest/gtest.h>

#include "aacenc_lib.h"

namespace {

class AacEncLibTest : public ::testing::Test {
 protected:
  void TearDown() override {
    if (encoder_ != nullptr) {
      EXPECT_EQ(aacEncClose(&encoder_), AACENC_OK);
    }
  }

  void Open(UINT encModules = 0, UINT maxChannels = 0) {
    ASSERT_EQ(aacEncOpen(&encoder_, encModules, maxChannels), AACENC_OK);
    ASSERT_NE(encoder_, nullptr);
  }

  void ConfigureLcStereoRaw() {
    ASSERT_EQ(aacEncoder_SetParam(encoder_, AACENC_AOT, AOT_AAC_LC), AACENC_OK);
    ASSERT_EQ(aacEncoder_SetParam(encoder_, AACENC_SAMPLERATE, 48000),
              AACENC_OK);
    ASSERT_EQ(aacEncoder_SetParam(encoder_, AACENC_CHANNELMODE, MODE_2),
              AACENC_OK);
    ASSERT_EQ(aacEncoder_SetParam(encoder_, AACENC_BITRATE, 64000), AACENC_OK);
    ASSERT_EQ(aacEncoder_SetParam(encoder_, AACENC_TRANSMUX, TT_MP4_RAW),
              AACENC_OK);
  }

  HANDLE_AACENCODER encoder_ = nullptr;
};

TEST_F(AacEncLibTest, OpenCloseValidateHandlesAndChannelLimits) {
  EXPECT_EQ(aacEncOpen(nullptr, 0, 0), AACENC_INVALID_HANDLE);
  EXPECT_EQ(aacEncClose(nullptr), AACENC_INVALID_HANDLE);
  EXPECT_EQ(aacEncClose(&encoder_), AACENC_OK);

  EXPECT_EQ(aacEncOpen(&encoder_, 0, 9), AACENC_INVALID_CONFIG);
  EXPECT_EQ(encoder_, nullptr);

  Open(0, 2);

  EXPECT_EQ(aacEncClose(&encoder_), AACENC_OK);
  EXPECT_EQ(encoder_, nullptr);
}

TEST_F(AacEncLibTest, SetParamAcceptsSupportedCoreTransportAndMetadataValues) {
  Open(0, 2);

  EXPECT_EQ(aacEncoder_SetParam(encoder_, AACENC_AOT, AOT_AAC_LC), AACENC_OK);
  EXPECT_EQ(aacEncoder_SetParam(encoder_, AACENC_BITRATE, 64000), AACENC_OK);
  EXPECT_EQ(aacEncoder_SetParam(encoder_, AACENC_BITRATEMODE, 0), AACENC_OK);
  EXPECT_EQ(aacEncoder_SetParam(encoder_, AACENC_BITRATEMODE, 5), AACENC_OK);
  EXPECT_EQ(aacEncoder_SetParam(encoder_, AACENC_SAMPLERATE, 44100),
            AACENC_OK);
  EXPECT_EQ(aacEncoder_SetParam(encoder_, AACENC_CHANNELMODE, MODE_2),
            AACENC_OK);
  EXPECT_EQ(aacEncoder_SetParam(encoder_, AACENC_BANDWIDTH, 12000),
            AACENC_OK);
  EXPECT_EQ(aacEncoder_SetParam(encoder_, AACENC_CHANNELORDER, 1), AACENC_OK);
  EXPECT_EQ(aacEncoder_SetParam(encoder_, AACENC_AFTERBURNER, 1), AACENC_OK);
  EXPECT_EQ(aacEncoder_SetParam(encoder_, AACENC_GRANULE_LENGTH, 512),
            AACENC_OK);
  EXPECT_EQ(aacEncoder_SetParam(encoder_, AACENC_GRANULE_LENGTH, 120),
            AACENC_OK);
  EXPECT_EQ(aacEncoder_SetParam(encoder_, AACENC_SBR_RATIO, 2), AACENC_OK);
  EXPECT_EQ(aacEncoder_SetParam(encoder_, AACENC_SBR_MODE, 1), AACENC_OK);
  EXPECT_EQ(aacEncoder_SetParam(encoder_, AACENC_TRANSMUX, TT_MP4_RAW),
            AACENC_OK);
  EXPECT_EQ(aacEncoder_SetParam(encoder_, AACENC_SIGNALING_MODE, 2),
            AACENC_OK);
  EXPECT_EQ(aacEncoder_SetParam(encoder_, AACENC_PROTECTION, 1), AACENC_OK);
  EXPECT_EQ(aacEncoder_SetParam(encoder_, AACENC_HEADER_PERIOD, 255),
            AACENC_OK);
  EXPECT_EQ(aacEncoder_SetParam(encoder_, AACENC_AUDIOMUXVER, 2), AACENC_OK);
  EXPECT_EQ(aacEncoder_SetParam(encoder_, AACENC_TPSUBFRAMES, 4), AACENC_OK);
  EXPECT_EQ(aacEncoder_SetParam(encoder_, AACENC_ANCILLARY_BITRATE, 1600),
            AACENC_OK);
  EXPECT_EQ(aacEncoder_SetParam(encoder_, AACENC_CONTROL_STATE,
                                AACENC_INIT_CONFIG | AACENC_RESET_INBUFFER),
            AACENC_OK);
  EXPECT_EQ(aacEncoder_SetParam(encoder_, AACENC_METADATA_MODE, 3),
            AACENC_OK);
  EXPECT_EQ(aacEncoder_SetParam(encoder_, AACENC_PEAK_BITRATE, 96000),
            AACENC_OK);
}

TEST_F(AacEncLibTest, SetParamRejectsUnsupportedValues) {
  Open(0, 2);

  EXPECT_EQ(aacEncoder_SetParam(encoder_, AACENC_AOT,
                                static_cast<UINT>(AOT_NULL_OBJECT)),
            AACENC_INVALID_CONFIG);
  EXPECT_EQ(aacEncoder_SetParam(encoder_, AACENC_BITRATEMODE, 6),
            AACENC_INVALID_CONFIG);
  EXPECT_EQ(aacEncoder_SetParam(encoder_, AACENC_SAMPLERATE, 12345),
            AACENC_INVALID_CONFIG);
  EXPECT_EQ(aacEncoder_SetParam(encoder_, AACENC_CHANNELMODE,
                                static_cast<UINT>(MODE_INVALID)),
            AACENC_INVALID_CONFIG);
  EXPECT_EQ(aacEncoder_SetParam(encoder_, AACENC_CHANNELORDER, 3),
            AACENC_INVALID_CONFIG);
  EXPECT_EQ(aacEncoder_SetParam(encoder_, AACENC_AFTERBURNER, 2),
            AACENC_INVALID_CONFIG);
  EXPECT_EQ(aacEncoder_SetParam(encoder_, AACENC_GRANULE_LENGTH, 777),
            AACENC_INVALID_CONFIG);
  EXPECT_EQ(aacEncoder_SetParam(encoder_, AACENC_SBR_RATIO, 3),
            AACENC_INVALID_CONFIG);
  EXPECT_EQ(aacEncoder_SetParam(encoder_, AACENC_TRANSMUX,
                                static_cast<UINT>(999)),
            AACENC_INVALID_CONFIG);
  EXPECT_EQ(aacEncoder_SetParam(encoder_, AACENC_SIGNALING_MODE, 3),
            AACENC_INVALID_CONFIG);
  EXPECT_EQ(aacEncoder_SetParam(encoder_, AACENC_PROTECTION, 2),
            AACENC_INVALID_CONFIG);
  EXPECT_EQ(aacEncoder_SetParam(encoder_, AACENC_HEADER_PERIOD, 256),
            AACENC_INVALID_CONFIG);
  EXPECT_EQ(aacEncoder_SetParam(encoder_, AACENC_AUDIOMUXVER, 3),
            AACENC_INVALID_CONFIG);
  EXPECT_EQ(aacEncoder_SetParam(encoder_, AACENC_TPSUBFRAMES, 0),
            AACENC_INVALID_CONFIG);
  EXPECT_EQ(aacEncoder_SetParam(encoder_, AACENC_METADATA_MODE, 4),
            AACENC_INVALID_CONFIG);
  EXPECT_EQ(aacEncoder_SetParam(encoder_, AACENC_NONE, 0),
            AACENC_UNSUPPORTED_PARAMETER);
}

TEST_F(AacEncLibTest, GetParamCoversConfiguredAndDefaultQueries) {
  Open(0, 2);

  EXPECT_EQ(aacEncoder_SetParam(encoder_, AACENC_CHANNELORDER, 1), AACENC_OK);
  EXPECT_EQ(aacEncoder_SetParam(encoder_, AACENC_PEAK_BITRATE, 96000),
            AACENC_OK);
  EXPECT_EQ(aacEncoder_SetParam(encoder_, AACENC_CONTROL_STATE,
                                AACENC_INIT_CONFIG | AACENC_RESET_INBUFFER),
            AACENC_OK);

  EXPECT_EQ(aacEncoder_GetParam(nullptr, AACENC_AOT), 0U);
  EXPECT_EQ(aacEncoder_GetParam(encoder_, AACENC_AOT), AOT_AAC_LC);
  EXPECT_EQ(aacEncoder_GetParam(encoder_, AACENC_BITRATE),
            static_cast<UINT>(-1));
  EXPECT_EQ(aacEncoder_GetParam(encoder_, AACENC_BITRATEMODE), 0U);
  EXPECT_EQ(aacEncoder_GetParam(encoder_, AACENC_SAMPLERATE), 0U);
  EXPECT_EQ(aacEncoder_GetParam(encoder_, AACENC_CHANNELMODE), MODE_UNKNOWN);
  EXPECT_EQ(aacEncoder_GetParam(encoder_, AACENC_BANDWIDTH), 0U);
  EXPECT_EQ(aacEncoder_GetParam(encoder_, AACENC_CHANNELORDER), 1U);
  EXPECT_EQ(aacEncoder_GetParam(encoder_, AACENC_AFTERBURNER), 0U);
  EXPECT_EQ(aacEncoder_GetParam(encoder_, AACENC_GRANULE_LENGTH),
            static_cast<UINT>(-1));
  EXPECT_EQ(aacEncoder_GetParam(encoder_, AACENC_SBR_RATIO), 0U);
  EXPECT_EQ(aacEncoder_GetParam(encoder_, AACENC_SBR_MODE), 0U);
  EXPECT_EQ(aacEncoder_GetParam(encoder_, AACENC_TRANSMUX), TT_UNKNOWN);
  EXPECT_EQ(aacEncoder_GetParam(encoder_, AACENC_SIGNALING_MODE), SIG_UNKNOWN);
  EXPECT_EQ(aacEncoder_GetParam(encoder_, AACENC_PROTECTION), 0U);
  EXPECT_EQ(aacEncoder_GetParam(encoder_, AACENC_HEADER_PERIOD), 255U);
  EXPECT_EQ(aacEncoder_GetParam(encoder_, AACENC_AUDIOMUXVER),
            static_cast<UINT>(-1));
  EXPECT_EQ(aacEncoder_GetParam(encoder_, AACENC_TPSUBFRAMES), 1U);
  EXPECT_EQ(aacEncoder_GetParam(encoder_, AACENC_ANCILLARY_BITRATE), 0U);
  EXPECT_EQ(aacEncoder_GetParam(encoder_, AACENC_CONTROL_STATE),
            AACENC_INIT_CONFIG | AACENC_RESET_INBUFFER);
  EXPECT_EQ(aacEncoder_GetParam(encoder_, AACENC_METADATA_MODE), 0U);
  EXPECT_EQ(aacEncoder_GetParam(encoder_, AACENC_PEAK_BITRATE), 96000U);
  EXPECT_EQ(aacEncoder_GetParam(encoder_, AACENC_NONE), 0U);
}

TEST_F(AacEncLibTest, EncodeValidatesHandleAndBufferDescriptors) {
  AACENC_OutArgs outargs = {};
  AACENC_InArgs inargs = {};
  std::array<UCHAR, 128> outBuffer = {};
  void* outPtrs[] = {outBuffer.data()};
  INT outIds[] = {OUT_BITSTREAM_DATA};
  INT outSizes[] = {static_cast<INT>(outBuffer.size())};
  INT outElSizes[] = {static_cast<INT>(sizeof(UCHAR))};
  AACENC_BufDesc outDesc = {};
  outDesc.numBufs = 1;
  outDesc.bufs = outPtrs;
  outDesc.bufferIdentifiers = outIds;
  outDesc.bufSizes = outSizes;
  outDesc.bufElSizes = outElSizes;

  AACENC_BufDesc invalidOutDesc = outDesc;
  invalidOutDesc.bufferIdentifiers = nullptr;

  EXPECT_EQ(aacEncEncode(nullptr, nullptr, nullptr, nullptr, nullptr),
            AACENC_INVALID_HANDLE);

  Open(0, 2);
  ConfigureLcStereoRaw();

  EXPECT_EQ(aacEncEncode(encoder_, nullptr, nullptr, nullptr, nullptr),
            AACENC_OK);
  EXPECT_EQ(aacEncEncode(encoder_, nullptr, &invalidOutDesc, &inargs, &outargs),
            AACENC_UNSUPPORTED_PARAMETER);
  EXPECT_EQ(aacEncEncode(encoder_, nullptr, &outDesc, &inargs, &outargs),
            AACENC_OK);
  EXPECT_EQ(outargs.numOutBytes, 0);
}

TEST_F(AacEncLibTest, InfoReportsInitializedConfiguration) {
  AACENC_InfoStruct info = {};

  EXPECT_EQ(aacEncInfo(nullptr, &info), AACENC_INVALID_HANDLE);

  Open(0, 2);
  ConfigureLcStereoRaw();
  ASSERT_EQ(aacEncEncode(encoder_, nullptr, nullptr, nullptr, nullptr),
            AACENC_OK);

  EXPECT_EQ(aacEncInfo(encoder_, nullptr), AACENC_INVALID_HANDLE);
  ASSERT_EQ(aacEncInfo(encoder_, &info), AACENC_OK);
  EXPECT_GT(info.maxOutBufBytes, 0);
  EXPECT_EQ(info.inputChannels, 2);
  EXPECT_GT(info.frameLength, 0);
  EXPECT_GT(info.confSize, 0U);
}

TEST(AacEncLibInfoTest, GetLibInfoRejectsInvalidTablesAndFillsFreeSlot) {
  EXPECT_EQ(aacEncGetLibInfo(nullptr), AACENC_INVALID_HANDLE);

  std::array<LIB_INFO, FDK_MODULE_LAST> fullInfo = {};
  for (auto& entry : fullInfo) {
    entry.module_id = FDK_TOOLS;
  }
  EXPECT_EQ(aacEncGetLibInfo(fullInfo.data()), AACENC_INIT_ERROR);

  std::array<LIB_INFO, FDK_MODULE_LAST> info = {};
  info[0].module_id = FDK_NONE;

  ASSERT_EQ(aacEncGetLibInfo(info.data()), AACENC_OK);
  EXPECT_EQ(info[0].module_id, FDK_TOOLS);

  bool foundAacEncoder = false;
  for (const auto& entry : info) {
    foundAacEncoder = foundAacEncoder || (entry.module_id == FDK_AACENC);
  }
  EXPECT_TRUE(foundAacEncoder);
}

}
