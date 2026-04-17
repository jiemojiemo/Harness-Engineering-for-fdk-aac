#include <algorithm>
#include <array>

#include <gtest/gtest.h>

#include "FDK_audio.h"
#include "pcmdmx_lib.h"

namespace {

constexpr INT kOneChannel = 1;
constexpr INT kTwoChannels = 2;
constexpr INT kSixChannels = 6;
constexpr INT kEightChannels = 8;

class PcmDmxHandle {
 public:
  PcmDmxHandle() {
    EXPECT_EQ(pcmDmx_Open(&handle_), PCMDMX_OK);
    EXPECT_NE(handle_, nullptr);
  }

  ~PcmDmxHandle() {
    if (handle_ != nullptr) {
      EXPECT_EQ(pcmDmx_Close(&handle_), PCMDMX_OK);
    }
  }

  HANDLE_PCM_DOWNMIX get() const { return handle_; }

 private:
  HANDLE_PCM_DOWNMIX handle_ = nullptr;
};

FDK_channelMapDescr MakePassThroughMapDescr() {
  FDK_channelMapDescr descr = {};
  FDK_chMapDescr_init(&descr, nullptr, 0, 1);
  return descr;
}

std::array<AUDIO_CHANNEL_TYPE, 8> MakeStereoChannelTypes() {
  std::array<AUDIO_CHANNEL_TYPE, 8> channel_types = {};
  channel_types[0] = ACT_FRONT;
  channel_types[1] = ACT_FRONT;
  return channel_types;
}

std::array<UCHAR, 8> MakeStereoChannelIndices() {
  std::array<UCHAR, 8> channel_indices = {};
  channel_indices[0] = 0;
  channel_indices[1] = 1;
  return channel_indices;
}

std::array<AUDIO_CHANNEL_TYPE, 8> MakeMonoChannelTypes() {
  std::array<AUDIO_CHANNEL_TYPE, 8> channel_types = {};
  channel_types[0] = ACT_FRONT;
  return channel_types;
}

std::array<UCHAR, 8> MakeMonoChannelIndices() {
  std::array<UCHAR, 8> channel_indices = {};
  channel_indices[0] = 0;
  return channel_indices;
}

std::array<UCHAR, 4> MakeValidMpeg4AncillaryData() {
  std::array<UCHAR, 4> data = {};
  FDK_BITSTREAM writer;
  FDKinitBitStream(&writer, data.data(), data.size(), 0, BS_WRITER);

  FDKwriteBits(&writer, 0xBC, 8);
  FDKwriteBits(&writer, 0, 4);
  FDKwriteBits(&writer, 0, 2);
  FDKwriteBits(&writer, 1, 1);
  FDKwriteBits(&writer, 0, 4);
  FDKwriteBits(&writer, 1, 1);
  FDKwriteBits(&writer, 0, 1);
  FDKwriteBits(&writer, 0, 1);
  FDKwriteBits(&writer, 0, 1);
  FDKwriteBits(&writer, 0, 1);
  FDKwriteBits(&writer, 1, 1);
  FDKwriteBits(&writer, 5, 3);
  FDKwriteBits(&writer, 1, 1);
  FDKwriteBits(&writer, 3, 3);

  return data;
}

TEST(PcmDmxLifecycleTest, OpenCloseAndGetLibInfoValidateArguments) {
  HANDLE_PCM_DOWNMIX handle = nullptr;
  LIB_INFO info[FDK_MODULE_LAST] = {};

  EXPECT_EQ(pcmDmx_Open(nullptr), PCMDMX_INVALID_HANDLE);
  ASSERT_EQ(pcmDmx_Open(&handle), PCMDMX_OK);
  ASSERT_NE(handle, nullptr);
  EXPECT_EQ(pcmDmx_Close(nullptr), PCMDMX_INVALID_HANDLE);
  EXPECT_EQ(pcmDmx_Close(&handle), PCMDMX_OK);
  EXPECT_EQ(handle, nullptr);

  EXPECT_EQ(pcmDmx_GetLibInfo(nullptr), PCMDMX_INVALID_ARGUMENT);

  FDKinitLibInfo(info);
  for (int i = 0; i < FDK_MODULE_LAST; ++i) {
    info[i].module_id = FDK_AACDEC;
  }
  EXPECT_EQ(pcmDmx_GetLibInfo(info), PCMDMX_INVALID_ARGUMENT);

  FDKinitLibInfo(info);
  ASSERT_EQ(pcmDmx_GetLibInfo(info), PCMDMX_OK);
  EXPECT_EQ(info[0].module_id, FDK_PCMDMX);
  EXPECT_NE(info[0].title, nullptr);
  EXPECT_NE(info[0].flags & CAPF_DMX_BLIND, 0u);
  EXPECT_NE(info[0].flags & CAPF_DMX_PCE, 0u);
}

TEST(PcmDmxParameterTest, SetParamRejectsInvalidValuesAndUnknownParameters) {
  PcmDmxHandle handle;

  EXPECT_EQ(pcmDmx_SetParam(nullptr, DMX_PROFILE_SETTING, DMX_PRFL_STANDARD),
            PCMDMX_INVALID_HANDLE);
  EXPECT_EQ(pcmDmx_SetParam(handle.get(), DMX_PROFILE_SETTING, 99),
            PCMDMX_UNABLE_TO_SET_PARAM);
  EXPECT_EQ(pcmDmx_SetParam(handle.get(), DMX_BS_DATA_DELAY, 2),
            PCMDMX_UNABLE_TO_SET_PARAM);
  EXPECT_EQ(pcmDmx_SetParam(handle.get(), MIN_NUMBER_OF_OUTPUT_CHANNELS, 3),
            PCMDMX_UNABLE_TO_SET_PARAM);
  EXPECT_EQ(pcmDmx_SetParam(handle.get(), MAX_NUMBER_OF_OUTPUT_CHANNELS, 3),
            PCMDMX_UNABLE_TO_SET_PARAM);
  EXPECT_EQ(pcmDmx_SetParam(handle.get(), DMX_DUAL_CHANNEL_MODE, 9),
            PCMDMX_UNABLE_TO_SET_PARAM);
  EXPECT_EQ(pcmDmx_SetParam(handle.get(), DMX_PSEUDO_SURROUND_MODE, 9),
            PCMDMX_UNABLE_TO_SET_PARAM);
  EXPECT_EQ(
      pcmDmx_SetParam(handle.get(), static_cast<PCMDMX_PARAM>(0x7fff), 0),
      PCMDMX_UNKNOWN_PARAM);
}

TEST(PcmDmxParameterTest,
     GetParamTracksUpdatedValuesAndResetRestoresDefaultParameters) {
  PcmDmxHandle handle;
  INT value = -1;

  ASSERT_EQ(pcmDmx_SetParam(handle.get(), DMX_PROFILE_SETTING,
                            DMX_PRFL_FORCE_MATRIX_MIX),
            PCMDMX_OK);
  ASSERT_EQ(pcmDmx_SetParam(handle.get(), DMX_BS_DATA_EXPIRY_FRAME, 7),
            PCMDMX_OK);
  ASSERT_EQ(pcmDmx_SetParam(handle.get(), DMX_BS_DATA_DELAY, 1), PCMDMX_OK);
  ASSERT_EQ(pcmDmx_SetParam(handle.get(), MAX_NUMBER_OF_OUTPUT_CHANNELS,
                            kTwoChannels),
            PCMDMX_OK);
  ASSERT_EQ(pcmDmx_SetParam(handle.get(), MIN_NUMBER_OF_OUTPUT_CHANNELS,
                            kEightChannels),
            PCMDMX_OK);
  ASSERT_EQ(pcmDmx_SetParam(handle.get(), DMX_DUAL_CHANNEL_MODE, CH2_MODE),
            PCMDMX_OK);
  ASSERT_EQ(
      pcmDmx_SetParam(handle.get(), DMX_PSEUDO_SURROUND_MODE, FORCE_PS_DMX),
      PCMDMX_OK);

  ASSERT_EQ(pcmDmx_GetParam(handle.get(), DMX_PROFILE_SETTING, &value),
            PCMDMX_OK);
  EXPECT_EQ(value, DMX_PRFL_FORCE_MATRIX_MIX);
  ASSERT_EQ(pcmDmx_GetParam(handle.get(), DMX_BS_DATA_EXPIRY_FRAME, &value),
            PCMDMX_OK);
  EXPECT_EQ(value, 7);
  ASSERT_EQ(pcmDmx_GetParam(handle.get(), DMX_BS_DATA_DELAY, &value),
            PCMDMX_OK);
  EXPECT_EQ(value, 1);
  ASSERT_EQ(pcmDmx_GetParam(handle.get(), MIN_NUMBER_OF_OUTPUT_CHANNELS, &value),
            PCMDMX_OK);
  EXPECT_EQ(value, kEightChannels);
  ASSERT_EQ(pcmDmx_GetParam(handle.get(), MAX_NUMBER_OF_OUTPUT_CHANNELS, &value),
            PCMDMX_OK);
  EXPECT_EQ(value, kEightChannels);
  ASSERT_EQ(pcmDmx_GetParam(handle.get(), DMX_DUAL_CHANNEL_MODE, &value),
            PCMDMX_OK);
  EXPECT_EQ(value, CH2_MODE);
  ASSERT_EQ(pcmDmx_GetParam(handle.get(), DMX_PSEUDO_SURROUND_MODE, &value),
            PCMDMX_OK);
  EXPECT_EQ(value, FORCE_PS_DMX);

  EXPECT_EQ(pcmDmx_GetParam(nullptr, DMX_PROFILE_SETTING, &value),
            PCMDMX_INVALID_HANDLE);
  EXPECT_EQ(pcmDmx_GetParam(handle.get(), DMX_PROFILE_SETTING, nullptr),
            PCMDMX_INVALID_HANDLE);
  EXPECT_EQ(
      pcmDmx_GetParam(handle.get(), static_cast<PCMDMX_PARAM>(0x7fff), &value),
      PCMDMX_UNKNOWN_PARAM);

  ASSERT_EQ(pcmDmx_Reset(handle.get(), PCMDMX_RESET_PARAMS), PCMDMX_OK);
  ASSERT_EQ(pcmDmx_GetParam(handle.get(), DMX_BS_DATA_EXPIRY_FRAME, &value),
            PCMDMX_OK);
  EXPECT_EQ(value, 0);
  ASSERT_EQ(pcmDmx_GetParam(handle.get(), DMX_BS_DATA_DELAY, &value),
            PCMDMX_OK);
  EXPECT_EQ(value, 0);
  ASSERT_EQ(pcmDmx_GetParam(handle.get(), MIN_NUMBER_OF_OUTPUT_CHANNELS, &value),
            PCMDMX_OK);
  EXPECT_EQ(value, 0);
  ASSERT_EQ(pcmDmx_GetParam(handle.get(), MAX_NUMBER_OF_OUTPUT_CHANNELS, &value),
            PCMDMX_OK);
  EXPECT_EQ(value, kSixChannels);
  ASSERT_EQ(pcmDmx_GetParam(handle.get(), DMX_DUAL_CHANNEL_MODE, &value),
            PCMDMX_OK);
  EXPECT_EQ(value, STEREO_MODE);
  ASSERT_EQ(pcmDmx_GetParam(handle.get(), DMX_PSEUDO_SURROUND_MODE, &value),
            PCMDMX_OK);
  EXPECT_EQ(value, NEVER_DO_PS_DMX);
}

TEST(PcmDmxApplyFrameTest, RejectsInvalidArgumentsAndBypassesIdentityProcessing) {
  PcmDmxHandle handle;
  FDK_channelMapDescr map_descr = MakePassThroughMapDescr();
  std::array<DMX_PCM, 4> pcm = {10, 20, 30, 40};
  const auto original = pcm;
  auto channel_types = MakeStereoChannelTypes();
  auto channel_indices = MakeStereoChannelIndices();
  INT scale = -1;

  INT n_channels = 2;
  EXPECT_EQ(pcmDmx_ApplyFrame(nullptr, pcm.data(), pcm.size(), 2, &n_channels, 1,
                              channel_types.data(), channel_indices.data(),
                              &map_descr, &scale),
            PCMDMX_INVALID_HANDLE);

  EXPECT_EQ(pcmDmx_ApplyFrame(handle.get(), pcm.data(), pcm.size(), 2,
                              &n_channels, 1, channel_types.data(),
                              channel_indices.data(), nullptr, &scale),
            PCMDMX_INVALID_HANDLE);
  EXPECT_EQ(pcmDmx_ApplyFrame(handle.get(), nullptr, pcm.size(), 2, &n_channels,
                              1, channel_types.data(), channel_indices.data(),
                              &map_descr, &scale),
            PCMDMX_INVALID_ARGUMENT);
  EXPECT_EQ(pcmDmx_ApplyFrame(handle.get(), pcm.data(), pcm.size(), 0,
                              &n_channels, 1, channel_types.data(),
                              channel_indices.data(), &map_descr, &scale),
            PCMDMX_INVALID_ARGUMENT);

  n_channels = 0;
  EXPECT_EQ(pcmDmx_ApplyFrame(handle.get(), pcm.data(), pcm.size(), 2,
                              &n_channels, 1, channel_types.data(),
                              channel_indices.data(), &map_descr, &scale),
            PCMDMX_INVALID_ARGUMENT);
  n_channels = 9;
  EXPECT_EQ(pcmDmx_ApplyFrame(handle.get(), pcm.data(), pcm.size(), 2,
                              &n_channels, 1, channel_types.data(),
                              channel_indices.data(), &map_descr, &scale),
            PCMDMX_INVALID_CH_CONFIG);

  ASSERT_EQ(
      pcmDmx_SetParam(handle.get(), MIN_NUMBER_OF_OUTPUT_CHANNELS, kTwoChannels),
      PCMDMX_OK);
  n_channels = 1;
  auto mono_types = MakeMonoChannelTypes();
  auto mono_indices = MakeMonoChannelIndices();
  EXPECT_EQ(pcmDmx_ApplyFrame(handle.get(), pcm.data(), 1, 2, &n_channels, 0,
                              mono_types.data(), mono_indices.data(),
                              &map_descr, nullptr),
            PCMDMX_OUTPUT_BUFFER_TOO_SMALL);

  ASSERT_EQ(pcmDmx_Reset(handle.get(), PCMDMX_RESET_PARAMS), PCMDMX_OK);
  n_channels = 2;
  scale = -1;
  ASSERT_EQ(pcmDmx_ApplyFrame(handle.get(), pcm.data(), pcm.size(), 2,
                              &n_channels, 1, channel_types.data(),
                              channel_indices.data(), &map_descr, &scale),
            PCMDMX_OK);
  EXPECT_EQ(n_channels, 2);
  EXPECT_EQ(scale, 0);
  EXPECT_EQ(pcm, original);
}

TEST(PcmDmxApplyFrameTest, Ch1ModeDependsOnlyOnTheFirstStereoChannel) {
  PcmDmxHandle handle;
  FDK_channelMapDescr map_descr = MakePassThroughMapDescr();
  std::array<DMX_PCM, 4> pcm = {1000, 100, 1000, 9000};
  auto channel_types = MakeStereoChannelTypes();
  auto channel_indices = MakeStereoChannelIndices();
  INT n_channels = 2;
  INT scale = -1;

  ASSERT_EQ(pcmDmx_SetParam(handle.get(), DMX_DUAL_CHANNEL_MODE, CH1_MODE),
            PCMDMX_OK);
  ASSERT_EQ(pcmDmx_ApplyFrame(handle.get(), pcm.data(), pcm.size(), 2,
                              &n_channels, 1, channel_types.data(),
                              channel_indices.data(), &map_descr, &scale),
            PCMDMX_OK);

  EXPECT_EQ(n_channels, 2);
  EXPECT_EQ(scale, 0);
  EXPECT_EQ(pcm[0], pcm[1]);
  EXPECT_EQ(pcm[2], pcm[3]);
  EXPECT_EQ(pcm[0], pcm[2]);
}

TEST(PcmDmxApplyFrameTest, Ch2ModeDependsOnlyOnTheSecondStereoChannel) {
  PcmDmxHandle handle;
  FDK_channelMapDescr map_descr = MakePassThroughMapDescr();
  std::array<DMX_PCM, 4> pcm = {100, 2000, 9000, 2000};
  auto channel_types = MakeStereoChannelTypes();
  auto channel_indices = MakeStereoChannelIndices();
  INT n_channels = 2;
  INT scale = -1;

  ASSERT_EQ(pcmDmx_SetParam(handle.get(), DMX_DUAL_CHANNEL_MODE, CH2_MODE),
            PCMDMX_OK);
  ASSERT_EQ(pcmDmx_ApplyFrame(handle.get(), pcm.data(), pcm.size(), 2,
                              &n_channels, 1, channel_types.data(),
                              channel_indices.data(), &map_descr, &scale),
            PCMDMX_OK);

  EXPECT_EQ(n_channels, 2);
  EXPECT_EQ(scale, 0);
  EXPECT_EQ(pcm[0], pcm[1]);
  EXPECT_EQ(pcm[2], pcm[3]);
  EXPECT_EQ(pcm[0], pcm[2]);
}

TEST(PcmDmxApplyFrameTest, MixedModeAveragesStereoSamplesIntoDualMono) {
  PcmDmxHandle handle;
  FDK_channelMapDescr map_descr = MakePassThroughMapDescr();
  std::array<DMX_PCM, 4> pcm = {10, 30, 14, 22};
  auto channel_types = MakeStereoChannelTypes();
  auto channel_indices = MakeStereoChannelIndices();
  INT n_channels = 2;

  ASSERT_EQ(pcmDmx_SetParam(handle.get(), DMX_DUAL_CHANNEL_MODE, MIXED_MODE),
            PCMDMX_OK);
  ASSERT_EQ(pcmDmx_ApplyFrame(handle.get(), pcm.data(), pcm.size(), 2,
                              &n_channels, 1, channel_types.data(),
                              channel_indices.data(), &map_descr, nullptr),
            PCMDMX_OK);

  EXPECT_EQ(n_channels, 2);
  EXPECT_EQ(pcm[0], static_cast<DMX_PCM>((10 >> 1) + (30 >> 1)));
  EXPECT_EQ(pcm[1], pcm[0]);
  EXPECT_EQ(pcm[2], static_cast<DMX_PCM>((14 >> 1) + (22 >> 1)));
  EXPECT_EQ(pcm[3], pcm[2]);
}

TEST(PcmDmxApplyFrameTest, UpmixesMonoInputByDuplicatingContentAndAddingZeros) {
  PcmDmxHandle handle;
  FDK_channelMapDescr map_descr = MakePassThroughMapDescr();
  std::array<DMX_PCM, 18> pcm = {11, 22, 33};
  std::array<DMX_PCM, 3> input = {11, 22, 33};
  auto channel_types = MakeMonoChannelTypes();
  auto channel_indices = MakeMonoChannelIndices();
  INT n_channels = 1;

  ASSERT_EQ(pcmDmx_SetParam(handle.get(), MIN_NUMBER_OF_OUTPUT_CHANNELS,
                            kSixChannels),
            PCMDMX_OK);
  ASSERT_EQ(pcmDmx_ApplyFrame(handle.get(), pcm.data(), pcm.size(), 3,
                              &n_channels, 0, channel_types.data(),
                              channel_indices.data(), &map_descr, nullptr),
            PCMDMX_OK);

  EXPECT_EQ(n_channels, kSixChannels);

  int copied_channels = 0;
  int silent_channels = 0;
  for (int channel = 0; channel < kSixChannels; ++channel) {
    const auto begin = pcm.begin() + channel * 3;
    const std::array<DMX_PCM, 3> channel_samples = {begin[0], begin[1],
                                                    begin[2]};

    if (channel_samples == input) {
      ++copied_channels;
    } else if (std::all_of(channel_samples.begin(), channel_samples.end(),
                           [](DMX_PCM sample) { return sample == 0; })) {
      ++silent_channels;
    }
  }

  EXPECT_EQ(copied_channels, 2);
  EXPECT_EQ(silent_channels, 4);
}

TEST(PcmDmxMetadataTest,
     ReadAncillaryDataAndMatrixMixdownValidateInputAndAcceptValidMetadata) {
  PcmDmxHandle handle;
  std::array<UCHAR, 2> short_data = {0xBC, 0x00};
  std::array<UCHAR, 4> invalid_sync = {0xAA, 0x00, 0x00, 0x00};
  auto valid_data = MakeValidMpeg4AncillaryData();

  EXPECT_EQ(pcmDmx_ReadDvbAncData(nullptr, valid_data.data(), valid_data.size(),
                                  0),
            PCMDMX_INVALID_HANDLE);
  EXPECT_EQ(pcmDmx_ReadDvbAncData(handle.get(), nullptr, valid_data.size(), 0),
            PCMDMX_CORRUPT_ANC_DATA);
  EXPECT_EQ(
      pcmDmx_ReadDvbAncData(handle.get(), short_data.data(), short_data.size(), 0),
      PCMDMX_CORRUPT_ANC_DATA);
  EXPECT_EQ(pcmDmx_ReadDvbAncData(handle.get(), invalid_sync.data(),
                                  invalid_sync.size(), 0),
            PCMDMX_CORRUPT_ANC_DATA);
  EXPECT_EQ(pcmDmx_ReadDvbAncData(handle.get(), valid_data.data(),
                                  valid_data.size(), 0),
            PCMDMX_OK);

  EXPECT_EQ(pcmDmx_SetMatrixMixdownFromPce(nullptr, 1, 2, 1),
            PCMDMX_INVALID_HANDLE);
  EXPECT_EQ(pcmDmx_SetMatrixMixdownFromPce(handle.get(), 0, 3, 1), PCMDMX_OK);
  EXPECT_EQ(pcmDmx_SetMatrixMixdownFromPce(handle.get(), 1, 7, 1), PCMDMX_OK);
  EXPECT_EQ(pcmDmx_Reset(handle.get(), PCMDMX_RESET_BS_DATA), PCMDMX_OK);
}

}  // namespace
