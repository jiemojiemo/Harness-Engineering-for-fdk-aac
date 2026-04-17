#include <array>
#include <initializer_list>
#include <utility>

#include <gtest/gtest.h>

#include "FDK_bitstream.h"
#include "FDK_qmf_domain.h"
#include "sac_dec.h"
#include "sac_dec_interface.h"
#include "sac_dec_lib.h"
#include "syslib_channelMapDescr.h"

constexpr int kMpsDataBufferSize = 2048;

enum MpegsAncStartStop {
  MPEGS_CONTINUE = 0,
  MPEGS_STOP = 1,
  MPEGS_START = 2,
  MPEGS_START_STOP = 3,
};

enum MpegsSyncState {
  MPEGS_SYNC_LOST = 0,
  MPEGS_SYNC_FOUND = 1,
  MPEGS_SYNC_COMPLETE = 2,
};

enum MpegsInitFlags {
  MPEGS_INIT_ENFORCE_REINIT = 0x00000001,
  MPEGS_INIT_CHANGE_OUTPUT_MODE = 0x00000010,
  MPEGS_INIT_CHANGE_TIME_FREQ_INTERFACE = 0x00000040,
  MPEGS_INIT_ERROR_PAYLOAD = 0x00000100,
  MPEGS_INIT_BS_INTERRUPTION = 0x00001000,
  MPEGS_INIT_CLEAR_HISTORY = 0x00002000,
  MPEGS_INIT_CHANGE_CONCEAL_PARAMS = 0x00100000,
};

struct MpegSurroundDecoder {
  HANDLE_FDK_QMF_DOMAIN pQmfDomain;
  UCHAR mpsData[kMpsDataBufferSize];
  INT mpsDataBits;
  SPATIAL_SPECIFIC_CONFIG spatialSpecificConfig[1];
  spatialDec* pSpatialDec;
  SPATIAL_SPECIFIC_CONFIG spatialSpecificConfigBackup;
  UCHAR mpegSurroundDecoderLevel;
  UCHAR mpegSurroundSscIsGlobalCfg;
  UCHAR mpegSurroundUseTimeInterface;
  SPATIAL_BS_FRAME bsFrames[1];
  BS_LL_STATE llState;
  UCHAR bsFrameParse;
  UCHAR bsFrameDecode;
  UCHAR bsFrameDelay;
  SPATIALDEC_PARAM mpegSurroundUserParams;
  SPATIAL_DEC_UPMIX_TYPE upmixType;
  int initFlags[1];
  MpegsAncStartStop ancStartStopPrev;
  MpegsSyncState fOnSync[1];
  SPATIAL_DEC_CONFIG decConfig;
};

namespace {

class MpegSurroundDecoderFixture : public ::testing::Test {
 protected:
  void SetUp() override { FDK_chMapDescr_init(&mapDescr_, nullptr, 0, 0); }

  void TearDown() override { mpegSurroundDecoder_Close(decoder_); }

  void OpenOuter() {
    ASSERT_EQ(mpegSurroundDecoder_Open(&decoder_, 0, &qmf_), MPS_OK);
  }

  void OpenFull() {
    if (decoder_ == nullptr) {
      OpenOuter();
    }
    ASSERT_EQ(mpegSurroundDecoder_Open(&decoder_, 0, &qmf_), MPS_OK);
  }

  FDK_BITSTREAM MakeReader(
      std::initializer_list<std::pair<UINT, UINT>> bitFields) {
    buffer_.fill(0);

    FDK_BITSTREAM writer = {};
    FDKinitBitStream(&writer, buffer_.data(), buffer_.size(), 0, BS_WRITER);
    for (const auto& field : bitFields) {
      FDKwriteBits(&writer, field.first, field.second);
    }

    FDK_BITSTREAM reader = {};
    FDKinitBitStream(&reader, buffer_.data(), buffer_.size(),
                     FDKgetValidBits(&writer), BS_READER);
    return reader;
  }

  FDK_QMF_DOMAIN qmf_{};
  FDK_channelMapDescr mapDescr_{};
  CMpegSurroundDecoder* decoder_ = nullptr;
  std::array<UCHAR, 32> buffer_{};
};

TEST_F(MpegSurroundDecoderFixture,
       OpenSeparatesOuterAndFullAllocationAndFreeMemReleasesCoreState) {
  OpenOuter();

  EXPECT_EQ(mpegSurroundDecoder_IsFullMpegSurroundDecoderInstanceAvailable(
                decoder_),
            SAC_INSTANCE_NOT_FULL_AVAILABLE);
  EXPECT_EQ(decoder_->pQmfDomain, &qmf_);
  EXPECT_EQ(decoder_->bsFrameDelay, 1);
  EXPECT_EQ(decoder_->bsFrameParse, 0);
  EXPECT_EQ(decoder_->bsFrameDecode, 0);
  EXPECT_EQ(decoder_->pSpatialDec, nullptr);

  OpenFull();

  EXPECT_EQ(mpegSurroundDecoder_IsFullMpegSurroundDecoderInstanceAvailable(
                decoder_),
            SAC_INSTANCE_FULL_AVAILABLE);
  ASSERT_NE(decoder_->pSpatialDec, nullptr);
  EXPECT_EQ(decoder_->mpegSurroundUserParams.outputMode,
            SACDEC_OUT_MODE_NORMAL);
  EXPECT_EQ(decoder_->mpegSurroundUserParams.blindEnable, 0);
  EXPECT_EQ(decoder_->mpegSurroundUserParams.bypassMode, 0);
  EXPECT_EQ(decoder_->mpegSurroundUseTimeInterface, 1);
  EXPECT_EQ(decoder_->upmixType, UPMIX_TYPE_NORMAL);
  EXPECT_NE(decoder_->initFlags[decoder_->bsFrameDecode] &
                MPEGS_INIT_ENFORCE_REINIT,
            0);
  EXPECT_EQ(decoder_->fOnSync[decoder_->bsFrameDecode], MPEGS_SYNC_LOST);
  EXPECT_EQ(decoder_->ancStartStopPrev, MPEGS_STOP);

  ASSERT_EQ(mpegSurroundDecoder_FreeMem(decoder_), MPS_OK);
  EXPECT_EQ(mpegSurroundDecoder_IsFullMpegSurroundDecoderInstanceAvailable(
                decoder_),
            SAC_INSTANCE_NOT_FULL_AVAILABLE);
  EXPECT_EQ(decoder_->pSpatialDec, nullptr);
}

TEST_F(MpegSurroundDecoderFixture, ConfigRejectsUnsupportedCoreCodec) {
  OpenOuter();

  UCHAR configChanged = 0;
  EXPECT_EQ(mpegSurroundDecoder_Config(decoder_, nullptr, AOT_AAC_LC, 48000,
                                       1024, 2, 0, 0, 0, 0, &configChanged),
            MPS_UNSUPPORTED_FORMAT);
}

TEST(MpegSurroundDecoderConfigQmfDomainTest, ReturnsInvalidHandleForNullDecoder) {
  EXPECT_EQ(mpegSurroundDecoder_ConfigureQmfDomain(nullptr, SAC_INTERFACE_TIME,
                                                   48000, AOT_ER_AAC_ELD),
            MPS_INVALID_HANDLE);
}

TEST_F(MpegSurroundDecoderFixture,
       ConfigureQmfDomainUsesGlobalConfigAndLowDelayFlags) {
  OpenFull();

  qmf_.globalConf.flags_requested = QMF_FLAG_CLDFB;
  decoder_->mpegSurroundSscIsGlobalCfg = 1;
  decoder_->spatialSpecificConfigBackup.coreCodec = AOT_ER_AAC_ELD;
  decoder_->spatialSpecificConfigBackup.samplingFreq = 24000;
  decoder_->spatialSpecificConfigBackup.nInputChannels = 1;
  decoder_->spatialSpecificConfigBackup.nOutputChannels = 2;

  ASSERT_EQ(mpegSurroundDecoder_ConfigureQmfDomain(
                decoder_, SAC_INTERFACE_TIME, 48000, AOT_ER_AAC_ELD),
            MPS_OK);

  EXPECT_EQ(qmf_.globalConf.nBandsAnalysis_requested, 32U);
  EXPECT_EQ(qmf_.globalConf.nBandsSynthesis_requested, 32U);
  EXPECT_EQ(qmf_.globalConf.nInputChannels_requested, 1U);
  EXPECT_EQ(qmf_.globalConf.nOutputChannels_requested, 2U);
  EXPECT_EQ(qmf_.globalConf.nQmfProcBands_requested, 64U);
  EXPECT_EQ(qmf_.globalConf.nQmfProcChannels_requested, 1U);
  EXPECT_NE(qmf_.globalConf.flags_requested & QMF_FLAG_MPSLDFB, 0U);
  EXPECT_EQ(qmf_.globalConf.flags_requested & QMF_FLAG_CLDFB, 0U);
}

TEST_F(MpegSurroundDecoderFixture,
       ConfigureQmfDomainUsesDecoderCapabilitiesWithoutGlobalConfig) {
  OpenFull();

  decoder_->mpegSurroundSscIsGlobalCfg = 0;

  ASSERT_EQ(mpegSurroundDecoder_ConfigureQmfDomain(decoder_, SAC_INTERFACE_TIME,
                                                   48000, AOT_AAC_LC),
            MPS_OK);

  EXPECT_EQ(qmf_.globalConf.nBandsAnalysis_requested, 64U);
  EXPECT_EQ(qmf_.globalConf.nBandsSynthesis_requested, 64U);
  EXPECT_EQ(qmf_.globalConf.nInputChannels_requested,
            static_cast<UINT>(
                decoder_->pSpatialDec->createParams.maxNumInputChannels));
  EXPECT_EQ(qmf_.globalConf.nOutputChannels_requested,
            static_cast<UINT>(
                decoder_->pSpatialDec->createParams.maxNumOutputChannels));
}

TEST_F(MpegSurroundDecoderFixture,
       ParseNoHeaderRejectsNullHandleAndEmptyBitstream) {
  int bits = 0;
  FDK_BITSTREAM empty = {};
  std::array<UCHAR, 1> bitBuffer{};
  FDKinitBitStream(&empty, bitBuffer.data(), bitBuffer.size(), 0, BS_READER);

  EXPECT_EQ(mpegSurroundDecoder_ParseNoHeader(nullptr, &empty, &bits, 0),
            MPS_INVALID_HANDLE);

  OpenOuter();
  EXPECT_EQ(mpegSurroundDecoder_ParseNoHeader(decoder_, &empty, &bits, 0),
            MPS_PARSE_ERROR);
  EXPECT_EQ(bits, 0);
}

TEST_F(MpegSurroundDecoderFixture, ParseMarksReservedAncTypesAsPayloadErrors) {
  OpenFull();

  FDK_BITSTREAM reader = MakeReader({{2U, 2U}, {0U, 2U}});
  int mpsDataBits = 4;

  EXPECT_EQ(mpegSurroundDecoder_Parse(decoder_, &reader, &mpsDataBits,
                                      AOT_AAC_LC, 48000, 1024, 0),
            MPS_OK);
  EXPECT_EQ(mpsDataBits, 0);
  EXPECT_NE(decoder_->initFlags[decoder_->bsFrameDecode] &
                MPEGS_INIT_ERROR_PAYLOAD,
            0);
}

TEST_F(MpegSurroundDecoderFixture,
       ParseMarksIllegalStopSequenceAsPayloadError) {
  OpenFull();
  decoder_->initFlags[decoder_->bsFrameDecode] = 0;
  decoder_->ancStartStopPrev = MPEGS_STOP;

  FDK_BITSTREAM reader = MakeReader({{0U, 2U}, {1U, 2U}});
  int mpsDataBits = 4;

  EXPECT_EQ(mpegSurroundDecoder_Parse(decoder_, &reader, &mpsDataBits,
                                      AOT_AAC_LC, 48000, 1024, 0),
            MPS_OK);
  EXPECT_EQ(mpsDataBits, 0);
  EXPECT_NE(decoder_->initFlags[decoder_->bsFrameDecode] &
                MPEGS_INIT_ERROR_PAYLOAD,
            0);
}

TEST_F(MpegSurroundDecoderFixture,
       ParseRejectsOversizedStartSegments) {
  OpenFull();

  FDK_BITSTREAM reader = MakeReader({{0U, 2U}, {2U, 2U}});
  int mpsDataBits = kMpsDataBufferSize * 8 + 12;

  EXPECT_EQ(mpegSurroundDecoder_Parse(decoder_, &reader, &mpsDataBits,
                                      AOT_AAC_LC, 48000, 1024, 0),
            MPS_NOTOK);
  EXPECT_EQ(mpsDataBits, kMpsDataBufferSize * 8 + 8);
}

TEST_F(MpegSurroundDecoderFixture,
       ApplyRejectsInvalidHandleMapDescriptorAndInputChannelCount) {
  PCM_MPS timeData[8] = {};
  AUDIO_CHANNEL_TYPE channelType[2] = {};
  UCHAR channelIndices[2] = {};
  int nChannels = 2;
  int frameSize = 4;
  int outHeadroom = 0;

  EXPECT_EQ(mpegSurroundDecoder_Apply(nullptr, timeData, timeData, 8, 4,
                                      &nChannels, &frameSize, 48000,
                                      AOT_AAC_LC, channelType, channelIndices,
                                      nullptr, 0, &outHeadroom),
            MPS_INVALID_HANDLE);

  OpenFull();

  EXPECT_EQ(mpegSurroundDecoder_Apply(decoder_, timeData, timeData, 8, 4,
                                      &nChannels, &frameSize, 48000,
                                      AOT_AAC_LC, channelType, channelIndices,
                                      nullptr, 0, &outHeadroom),
            MPS_INVALID_HANDLE);

  nChannels = 3;
  EXPECT_EQ(mpegSurroundDecoder_Apply(decoder_, timeData, timeData, 8, 4,
                                      &nChannels, &frameSize, 48000,
                                      AOT_AAC_LC, channelType, channelIndices,
                                      &mapDescr_, 0, &outHeadroom),
            MPS_NOTOK);
}

TEST(MpegSurroundDecoderGetLibInfoTest, FillsNextFreeSlotAndRejectsFullArray) {
  EXPECT_EQ(mpegSurroundDecoder_GetLibInfo(nullptr), -1);

  LIB_INFO info[FDK_MODULE_LAST] = {};
  FDKinitLibInfo(info);
  ASSERT_EQ(mpegSurroundDecoder_GetLibInfo(info), 0);
  EXPECT_EQ(info[0].module_id, FDK_MPSDEC);
  EXPECT_STREQ(info[0].title, "MPEG Surround Decoder");
  EXPECT_EQ(info[0].flags,
            CAPF_MPS_LD | CAPF_MPS_USAC | CAPF_MPS_HQ | CAPF_MPS_1CH_IN |
                CAPF_MPS_2CH_OUT);

  for (int i = 0; i < FDK_MODULE_LAST; ++i) {
    info[i].module_id = FDK_AACDEC;
  }
  EXPECT_EQ(mpegSurroundDecoder_GetLibInfo(info), -1);
}

TEST_F(MpegSurroundDecoderFixture, SetParamValidatesValuesAndUpdatesFlags) {
  OpenFull();

  EXPECT_EQ(mpegSurroundDecoder_SetParam(nullptr, SACDEC_OUTPUT_MODE,
                                         SACDEC_OUT_MODE_NORMAL),
            MPS_INVALID_HANDLE);

  decoder_->initFlags[decoder_->bsFrameDecode] = 0;
  EXPECT_EQ(mpegSurroundDecoder_SetParam(decoder_, SACDEC_OUTPUT_MODE, 7),
            MPS_INVALID_PARAMETER);
  EXPECT_EQ(decoder_->initFlags[decoder_->bsFrameDecode], 0);

  EXPECT_EQ(mpegSurroundDecoder_SetParam(decoder_, SACDEC_OUTPUT_MODE,
                                         SACDEC_OUT_MODE_STEREO),
            MPS_OK);
  EXPECT_NE(decoder_->initFlags[decoder_->bsFrameDecode] &
                MPEGS_INIT_CHANGE_OUTPUT_MODE,
            0);

  decoder_->initFlags[decoder_->bsFrameDecode] = 0;
  EXPECT_EQ(mpegSurroundDecoder_SetParam(decoder_, SACDEC_INTERFACE, 0),
            MPS_OK);
  EXPECT_NE(decoder_->initFlags[decoder_->bsFrameDecode] &
                MPEGS_INIT_CHANGE_TIME_FREQ_INTERFACE,
            0);
  EXPECT_EQ(mpegSurroundDecoder_SetParam(decoder_, SACDEC_INTERFACE, 2),
            MPS_INVALID_PARAMETER);

  decoder_->initFlags[decoder_->bsFrameDecode] = 0;
  EXPECT_EQ(mpegSurroundDecoder_SetParam(decoder_, SACDEC_BS_INTERRUPTION, 1),
            MPS_OK);
  EXPECT_NE(decoder_->initFlags[decoder_->bsFrameDecode] &
                MPEGS_INIT_BS_INTERRUPTION,
            0);
  EXPECT_EQ(decoder_->fOnSync[decoder_->bsFrameDecode], MPEGS_SYNC_LOST);
  EXPECT_EQ(decoder_->ancStartStopPrev, MPEGS_STOP);

  decoder_->initFlags[decoder_->bsFrameDecode] = 0;
  EXPECT_EQ(mpegSurroundDecoder_SetParam(decoder_, SACDEC_CLEAR_HISTORY, 1),
            MPS_OK);
  EXPECT_NE(decoder_->initFlags[decoder_->bsFrameDecode] &
                MPEGS_INIT_CLEAR_HISTORY,
            0);

  decoder_->initFlags[decoder_->bsFrameDecode] = 0;
  EXPECT_EQ(mpegSurroundDecoder_SetParam(decoder_,
                                         SACDEC_CONCEAL_NUM_KEEP_FRAMES, -1),
            MPS_INVALID_PARAMETER);
  EXPECT_EQ(mpegSurroundDecoder_SetParam(
                decoder_, SACDEC_CONCEAL_FADE_OUT_SLOPE_LENGTH, 2),
            MPS_OK);
  EXPECT_EQ(mpegSurroundDecoder_SetParam(
                decoder_, SACDEC_CONCEAL_FADE_IN_SLOPE_LENGTH, 3),
            MPS_OK);
  EXPECT_EQ(mpegSurroundDecoder_SetParam(
                decoder_, SACDEC_CONCEAL_NUM_RELEASE_FRAMES, 4),
            MPS_OK);
  EXPECT_NE(decoder_->initFlags[decoder_->bsFrameDecode] &
                MPEGS_INIT_CHANGE_CONCEAL_PARAMS,
            0);
}

TEST_F(MpegSurroundDecoderFixture,
       IsPseudoLRAndGetDelayReflectCurrentDecoderState) {
  OpenFull();

  int pseudoLr = 0;
  EXPECT_EQ(mpegSurroundDecoder_IsPseudoLR(nullptr, &pseudoLr),
            MPS_INVALID_HANDLE);

  decoder_->spatialSpecificConfig[decoder_->bsFrameDecode].bsPseudoLr = 1;
  EXPECT_EQ(mpegSurroundDecoder_IsPseudoLR(decoder_, &pseudoLr), MPS_OK);
  EXPECT_EQ(pseudoLr, 1);

  decoder_->spatialSpecificConfig[decoder_->bsFrameDecode].coreCodec =
      AOT_ER_AAC_ELD;
  EXPECT_EQ(mpegSurroundDecoder_GetDelay(decoder_), 256U);

  decoder_->spatialSpecificConfig[decoder_->bsFrameDecode].coreCodec =
      AOT_AAC_LC;
  decoder_->mpegSurroundUseTimeInterface = 1;
  EXPECT_EQ(mpegSurroundDecoder_GetDelay(decoder_), 1281U);

  decoder_->mpegSurroundUseTimeInterface = 0;
  EXPECT_EQ(mpegSurroundDecoder_GetDelay(decoder_), 577U);

  decoder_->spatialSpecificConfig[decoder_->bsFrameDecode].coreCodec = AOT_USAC;
  EXPECT_EQ(mpegSurroundDecoder_GetDelay(decoder_), 0U);
}

}  // namespace
