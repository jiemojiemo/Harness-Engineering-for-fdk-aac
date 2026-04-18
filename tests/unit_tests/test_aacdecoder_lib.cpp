#include <array>

#include <gtest/gtest.h>

#include "aacdecoder.h"
#include "aacdecoder_lib.h"

namespace {

class AacDecoderLibTest : public ::testing::Test {
 protected:
  void SetUp() override { decoder_ = aacDecoder_Open(TT_MP4_RAW, 1); }

  void TearDown() override { aacDecoder_Close(decoder_); }

  HANDLE_AACDECODER decoder_ = nullptr;
};

std::array<UCHAR, 12> MakeBox(const char type[4]) {
  std::array<UCHAR, 12> box = {};
  box[3] = 12;
  box[4] = static_cast<UCHAR>(type[0]);
  box[5] = static_cast<UCHAR>(type[1]);
  box[6] = static_cast<UCHAR>(type[2]);
  box[7] = static_cast<UCHAR>(type[3]);
  return box;
}

TEST_F(AacDecoderLibTest, OpenInitializesPublicDecoderSubsystems) {
  ASSERT_NE(decoder_, nullptr);

  EXPECT_EQ(decoder_->nrOfLayers, 1u);
  EXPECT_NE(decoder_->hInput, nullptr);
  EXPECT_NE(decoder_->hSbrDecoder, nullptr);
  EXPECT_NE(decoder_->pMpegSurroundDecoder, nullptr);
  EXPECT_NE(decoder_->hUniDrcDecoder, nullptr);
  EXPECT_NE(decoder_->hPcmUtils, nullptr);
  EXPECT_NE(decoder_->hLimiter, nullptr);
  EXPECT_EQ(decoder_->qmfModeUser, NOT_DEFINED);
  EXPECT_EQ(decoder_->defaultTargetLoudness, 96);
  EXPECT_EQ(decoder_->limiterEnableUser, static_cast<UCHAR>(-1));
}

TEST(AacDecoderLibHandleTest, RejectsNullHandleForFreeBytesAndDecode) {
  UINT free_bytes = 123;
  EXPECT_EQ(aacDecoder_GetFreeBytes(nullptr, &free_bytes),
            AAC_DEC_INVALID_HANDLE);
  EXPECT_EQ(free_bytes, 0u);

  std::array<INT_PCM, 128> pcm = {};
  EXPECT_EQ(aacDecoder_DecodeFrame(nullptr, pcm.data(), pcm.size(), 0u),
            AAC_DEC_INVALID_HANDLE);
  EXPECT_NO_FATAL_FAILURE(aacDecoder_Close(nullptr));
}

TEST_F(AacDecoderLibTest, ReportsFreeBytesAndConsumesFillInput) {
  ASSERT_NE(decoder_, nullptr);
  UINT free_bytes = 0;
  ASSERT_EQ(aacDecoder_GetFreeBytes(decoder_, &free_bytes), AAC_DEC_OK);
  EXPECT_GT(free_bytes, 0u);

  std::array<UCHAR, 4> payload = {0x12, 0x10, 0, 0};
  UCHAR* buffers[1] = {payload.data()};
  const UINT buffer_sizes[1] = {static_cast<UINT>(payload.size())};
  UINT bytes_valid[1] = {static_cast<UINT>(payload.size())};

  EXPECT_EQ(aacDecoder_Fill(decoder_, buffers, buffer_sizes, bytes_valid),
            AAC_DEC_OK);
  EXPECT_LT(bytes_valid[0], buffer_sizes[0]);
}

TEST_F(AacDecoderLibTest, DecodeWithoutInputReportsNotEnoughBits) {
  ASSERT_NE(decoder_, nullptr);
  std::array<INT_PCM, 2048> pcm = {};

  EXPECT_EQ(aacDecoder_DecodeFrame(decoder_, pcm.data(), pcm.size(), 0u),
            AAC_DEC_NOT_ENOUGH_BITS);
}

TEST_F(AacDecoderLibTest, ConfigRawAcceptsEmptyConfigAndRejectsInvalidAsc) {
  ASSERT_NE(decoder_, nullptr);

  UCHAR* empty_conf[1] = {nullptr};
  const UINT empty_length[1] = {0};
  EXPECT_EQ(aacDecoder_ConfigRaw(decoder_, empty_conf, empty_length),
            AAC_DEC_OK);

  std::array<UCHAR, 2> invalid_asc = {0, 0};
  UCHAR* invalid_conf[1] = {invalid_asc.data()};
  const UINT invalid_length[1] = {static_cast<UINT>(invalid_asc.size())};
  EXPECT_NE(aacDecoder_ConfigRaw(decoder_, invalid_conf, invalid_length),
            AAC_DEC_OK);
}

TEST_F(AacDecoderLibTest, RawISOBMFFDataValidatesBoxBoundariesAndTypes) {
  ASSERT_NE(decoder_, nullptr);

  std::array<UCHAR, 7> too_short = {};
  EXPECT_EQ(aacDecoder_RawISOBMFFData(decoder_, too_short.data(),
                                      too_short.size()),
            AAC_DEC_UNKNOWN);

  std::array<UCHAR, 8> truncated = {};
  truncated[3] = 12;
  EXPECT_EQ(aacDecoder_RawISOBMFFData(decoder_, truncated.data(),
                                      truncated.size()),
            AAC_DEC_UNKNOWN);

  std::array<UCHAR, 8> header_only = {};
  header_only[3] = 8;
  EXPECT_EQ(aacDecoder_RawISOBMFFData(decoder_, header_only.data(),
                                      header_only.size()),
            AAC_DEC_UNKNOWN);

  auto unknown = MakeBox("zzzz");
  EXPECT_EQ(aacDecoder_RawISOBMFFData(decoder_, unknown.data(),
                                      unknown.size()),
            AAC_DEC_OK);

  auto loudness = MakeBox("ludt");
  EXPECT_EQ(aacDecoder_RawISOBMFFData(decoder_, loudness.data(),
                                      loudness.size()),
            AAC_DEC_UNKNOWN);
}

TEST(AacDecoderLibSetParamTest, RejectsNullHandleAndInvalidRanges) {
  EXPECT_EQ(aacDecoder_SetParam(nullptr, AAC_PCM_MIN_OUTPUT_CHANNELS, 0),
            AAC_DEC_INVALID_HANDLE);

  HANDLE_AACDECODER decoder = aacDecoder_Open(TT_MP4_RAW, 1);
  ASSERT_NE(decoder, nullptr);

  EXPECT_EQ(aacDecoder_SetParam(decoder, AAC_PCM_MIN_OUTPUT_CHANNELS, -2),
            AAC_DEC_SET_PARAM_FAIL);
  EXPECT_EQ(aacDecoder_SetParam(decoder, AAC_PCM_MIN_OUTPUT_CHANNELS, 9),
            AAC_DEC_SET_PARAM_FAIL);
  EXPECT_EQ(aacDecoder_SetParam(decoder, AAC_PCM_MAX_OUTPUT_CHANNELS, -2),
            AAC_DEC_SET_PARAM_FAIL);
  EXPECT_EQ(aacDecoder_SetParam(decoder, AAC_PCM_MAX_OUTPUT_CHANNELS, 9),
            AAC_DEC_SET_PARAM_FAIL);
  EXPECT_EQ(aacDecoder_SetParam(decoder, AAC_PCM_LIMITER_ENABLE, -3),
            AAC_DEC_SET_PARAM_FAIL);
  EXPECT_EQ(aacDecoder_SetParam(decoder, AAC_PCM_LIMITER_ENABLE, 2),
            AAC_DEC_SET_PARAM_FAIL);
  EXPECT_EQ(aacDecoder_SetParam(decoder, AAC_PCM_LIMITER_ATTACK_TIME, 0),
            AAC_DEC_SET_PARAM_FAIL);
  EXPECT_EQ(aacDecoder_SetParam(decoder, AAC_PCM_LIMITER_RELEAS_TIME, 0),
            AAC_DEC_SET_PARAM_FAIL);
  EXPECT_EQ(aacDecoder_SetParam(decoder, AAC_METADATA_PROFILE, 99),
            AAC_DEC_SET_PARAM_FAIL);
  EXPECT_EQ(aacDecoder_SetParam(decoder, AAC_METADATA_EXPIRY_TIME, -1),
            AAC_DEC_SET_PARAM_FAIL);
  EXPECT_EQ(aacDecoder_SetParam(decoder, AAC_PCM_OUTPUT_CHANNEL_MAPPING, -1),
            AAC_DEC_SET_PARAM_FAIL);
  EXPECT_EQ(aacDecoder_SetParam(decoder, AAC_PCM_OUTPUT_CHANNEL_MAPPING, 2),
            AAC_DEC_SET_PARAM_FAIL);
  EXPECT_EQ(aacDecoder_SetParam(decoder, AAC_QMF_LOWPOWER, -2),
            AAC_DEC_SET_PARAM_FAIL);
  EXPECT_EQ(aacDecoder_SetParam(decoder, AAC_QMF_LOWPOWER, 2),
            AAC_DEC_SET_PARAM_FAIL);
  EXPECT_EQ(aacDecoder_SetParam(decoder, AAC_DRC_ATTENUATION_FACTOR, -1),
            AAC_DEC_SET_PARAM_FAIL);
  EXPECT_EQ(aacDecoder_SetParam(decoder, AAC_DRC_ATTENUATION_FACTOR, 128),
            AAC_DEC_SET_PARAM_FAIL);
  EXPECT_EQ(aacDecoder_SetParam(decoder, AAC_DRC_BOOST_FACTOR, -1),
            AAC_DEC_SET_PARAM_FAIL);
  EXPECT_EQ(aacDecoder_SetParam(decoder, AAC_DRC_BOOST_FACTOR, 128),
            AAC_DEC_SET_PARAM_FAIL);
  EXPECT_EQ(aacDecoder_SetParam(decoder, AAC_DRC_REFERENCE_LEVEL, 39),
            AAC_DEC_SET_PARAM_FAIL);
  EXPECT_EQ(aacDecoder_SetParam(decoder, AAC_DRC_REFERENCE_LEVEL, 128),
            AAC_DEC_SET_PARAM_FAIL);
  EXPECT_EQ(aacDecoder_SetParam(decoder, AAC_UNIDRC_SET_EFFECT, -2),
            AAC_DEC_SET_PARAM_FAIL);
  EXPECT_EQ(aacDecoder_SetParam(decoder, AAC_UNIDRC_SET_EFFECT, 7),
            AAC_DEC_SET_PARAM_FAIL);
  EXPECT_EQ(aacDecoder_SetParam(decoder, static_cast<AACDEC_PARAM>(0x7fff), 0),
            AAC_DEC_SET_PARAM_FAIL);

  aacDecoder_Close(decoder);
}

TEST_F(AacDecoderLibTest, SetParamAcceptsPcmMetadataAndQmfSettings) {
  ASSERT_NE(decoder_, nullptr);

  EXPECT_EQ(aacDecoder_SetParam(decoder_, AAC_PCM_MIN_OUTPUT_CHANNELS, -1),
            AAC_DEC_OK);
  EXPECT_EQ(aacDecoder_SetParam(decoder_, AAC_PCM_MIN_OUTPUT_CHANNELS, 2),
            AAC_DEC_OK);
  EXPECT_EQ(aacDecoder_SetParam(decoder_, AAC_PCM_MAX_OUTPUT_CHANNELS, -1),
            AAC_DEC_OK);
  EXPECT_EQ(aacDecoder_SetParam(decoder_, AAC_PCM_MAX_OUTPUT_CHANNELS, 2),
            AAC_DEC_OK);
  EXPECT_EQ(aacDecoder_SetParam(decoder_, AAC_PCM_DUAL_CHANNEL_OUTPUT_MODE, 0),
            AAC_DEC_OK);
  EXPECT_EQ(aacDecoder_SetParam(decoder_, AAC_PCM_LIMITER_ENABLE, -2),
            AAC_DEC_OK);
  EXPECT_EQ(decoder_->limiterEnableUser, static_cast<UCHAR>(-2));
  EXPECT_EQ(aacDecoder_SetParam(decoder_, AAC_PCM_LIMITER_ENABLE, 1),
            AAC_DEC_OK);
  EXPECT_EQ(decoder_->limiterEnableUser, 1);
  EXPECT_EQ(aacDecoder_SetParam(decoder_, AAC_PCM_LIMITER_ATTACK_TIME, 1),
            AAC_DEC_OK);
  EXPECT_EQ(aacDecoder_SetParam(decoder_, AAC_PCM_LIMITER_RELEAS_TIME, 1),
            AAC_DEC_OK);

  EXPECT_EQ(aacDecoder_SetParam(decoder_, AAC_METADATA_PROFILE,
                                AAC_MD_PROFILE_MPEG_STANDARD),
            AAC_DEC_OK);
  EXPECT_EQ(aacDecoder_SetParam(decoder_, AAC_METADATA_PROFILE,
                                AAC_MD_PROFILE_MPEG_LEGACY),
            AAC_DEC_OK);
  EXPECT_EQ(aacDecoder_SetParam(decoder_, AAC_METADATA_PROFILE,
                                AAC_MD_PROFILE_MPEG_LEGACY_PRIO),
            AAC_DEC_OK);
  decoder_->streamInfo.aacSampleRate = 48000;
  decoder_->streamInfo.aacSamplesPerFrame = 1024;
  EXPECT_EQ(aacDecoder_SetParam(decoder_, AAC_METADATA_PROFILE,
                                AAC_MD_PROFILE_ARIB_JAPAN),
            AAC_DEC_OK);
  EXPECT_EQ(decoder_->metadataExpiry, 550);
  EXPECT_EQ(aacDecoder_SetParam(decoder_, AAC_METADATA_EXPIRY_TIME, 1000),
            AAC_DEC_OK);
  EXPECT_EQ(decoder_->metadataExpiry, 1000);

  EXPECT_EQ(aacDecoder_SetParam(decoder_, AAC_PCM_OUTPUT_CHANNEL_MAPPING, 0),
            AAC_DEC_OK);
  EXPECT_EQ(aacDecoder_SetParam(decoder_, AAC_PCM_OUTPUT_CHANNEL_MAPPING, 1),
            AAC_DEC_OK);
  EXPECT_EQ(aacDecoder_SetParam(decoder_, AAC_QMF_LOWPOWER, -1), AAC_DEC_OK);
  EXPECT_EQ(decoder_->qmfModeUser, NOT_DEFINED);
  EXPECT_EQ(aacDecoder_SetParam(decoder_, AAC_QMF_LOWPOWER, 0), AAC_DEC_OK);
  EXPECT_EQ(decoder_->qmfModeUser, MODE_HQ);
  EXPECT_EQ(aacDecoder_SetParam(decoder_, AAC_QMF_LOWPOWER, 1), AAC_DEC_OK);
  EXPECT_EQ(decoder_->qmfModeUser, MODE_LP);
}

TEST_F(AacDecoderLibTest, SetParamAcceptsDrcConcealmentAndTransportSettings) {
  ASSERT_NE(decoder_, nullptr);

  EXPECT_EQ(aacDecoder_SetParam(decoder_, AAC_DRC_ATTENUATION_FACTOR, 0),
            AAC_DEC_OK);
  EXPECT_EQ(aacDecoder_SetParam(decoder_, AAC_DRC_ATTENUATION_FACTOR, 127),
            AAC_DEC_OK);
  EXPECT_EQ(aacDecoder_SetParam(decoder_, AAC_DRC_BOOST_FACTOR, 0), AAC_DEC_OK);
  EXPECT_EQ(aacDecoder_SetParam(decoder_, AAC_DRC_BOOST_FACTOR, 127),
            AAC_DEC_OK);
  EXPECT_EQ(aacDecoder_SetParam(decoder_, AAC_DRC_REFERENCE_LEVEL, -1),
            AAC_DEC_OK);
  EXPECT_EQ(aacDecoder_SetParam(decoder_, AAC_DRC_REFERENCE_LEVEL, 40),
            AAC_DEC_OK);
  EXPECT_EQ(decoder_->defaultTargetLoudness, 40);
  EXPECT_EQ(aacDecoder_SetParam(decoder_, AAC_DRC_REFERENCE_LEVEL, 127),
            AAC_DEC_OK);
  EXPECT_EQ(decoder_->defaultTargetLoudness, 127);
  EXPECT_EQ(aacDecoder_SetParam(decoder_, AAC_DRC_HEAVY_COMPRESSION, 1),
            AAC_DEC_OK);
  EXPECT_EQ(aacDecoder_SetParam(decoder_, AAC_DRC_DEFAULT_PRESENTATION_MODE,
                                AAC_DRC_PARAMETER_HANDLING_DISABLED),
            AAC_DEC_OK);
  EXPECT_EQ(aacDecoder_SetParam(decoder_, AAC_DRC_DEFAULT_PRESENTATION_MODE,
                                AAC_DRC_PRESENTATION_MODE_1_DEFAULT),
            AAC_DEC_OK);
  EXPECT_EQ(aacDecoder_SetParam(decoder_, AAC_DRC_ENC_TARGET_LEVEL, 127),
            AAC_DEC_OK);
  EXPECT_EQ(aacDecoder_SetParam(decoder_, AAC_UNIDRC_SET_EFFECT, -1),
            AAC_DEC_OK);
  EXPECT_EQ(aacDecoder_SetParam(decoder_, AAC_UNIDRC_SET_EFFECT, 6),
            AAC_DEC_OK);
  EXPECT_EQ(aacDecoder_SetParam(decoder_, AAC_UNIDRC_ALBUM_MODE, 1),
            AAC_DEC_OK);

  decoder_->streamInfo.numLostAccessUnits = 2;
  decoder_->streamInfo.numBadBytes = 3;
  decoder_->streamInfo.numTotalBytes = 4;
  EXPECT_EQ(aacDecoder_SetParam(decoder_, AAC_TPDEC_CLEAR_BUFFER, 1),
            AAC_DEC_OK);
  EXPECT_EQ(decoder_->streamInfo.numLostAccessUnits, 0);
  EXPECT_EQ(decoder_->streamInfo.numBadBytes, 0);
  EXPECT_EQ(decoder_->streamInfo.numTotalBytes, 0);

  EXPECT_EQ(aacDecoder_SetParam(decoder_, AAC_CONCEAL_METHOD, 0), AAC_DEC_OK);
  EXPECT_EQ(decoder_->concealMethodUser, ConcealMethodMute);
  EXPECT_EQ(aacDecoder_SetParam(decoder_, AAC_CONCEAL_METHOD, 1), AAC_DEC_OK);
  EXPECT_EQ(decoder_->concealMethodUser, ConcealMethodNoise);

  decoder_->flags[0] = AC_USAC;
  EXPECT_EQ(aacDecoder_SetParam(decoder_, AAC_CONCEAL_METHOD, 2),
            AAC_DEC_SET_PARAM_FAIL);
}

TEST(AacDecoderLibInfoTest, GetLibInfoRejectsInvalidTablesAndFillsFreeSlot) {
  EXPECT_EQ(aacDecoder_GetLibInfo(nullptr), -1);

  std::array<LIB_INFO, FDK_MODULE_LAST> full_info = {};
  for (LIB_INFO& entry : full_info) {
    entry.module_id = FDK_TOOLS;
  }
  EXPECT_EQ(aacDecoder_GetLibInfo(full_info.data()), -1);

  std::array<LIB_INFO, FDK_MODULE_LAST> info = {};
  FDKinitLibInfo(info.data());
  ASSERT_EQ(aacDecoder_GetLibInfo(info.data()), 0);

  bool found_decoder = false;
  for (const LIB_INFO& entry : info) {
    found_decoder = found_decoder || (entry.module_id == FDK_AACDEC);
  }
  EXPECT_TRUE(found_decoder);
}

}  // namespace
