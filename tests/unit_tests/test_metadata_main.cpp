#include <algorithm>
#include <array>
#include <vector>

#include <gtest/gtest.h>

#include "metadata_main.h"

namespace {

constexpr UINT kFrameLength = 32;
constexpr UINT kSampleRate = 48000;

std::vector<INT_PCM> MakePlanarRampSamples(UINT channels, UINT frame_length,
                                           INT_PCM base) {
  std::vector<INT_PCM> samples(channels * frame_length, 0);

  for (UINT channel = 0; channel < channels; ++channel) {
    for (UINT sample = 0; sample < frame_length; ++sample) {
      samples[channel * frame_length + sample] =
          static_cast<INT_PCM>(base + channel * 1000 + sample);
    }
  }

  return samples;
}

AACENC_MetaData MakeMetadataTemplate() {
  AACENC_MetaData metadata = {};
  metadata.drc_profile = AACENC_METADATA_DRC_FILMSTANDARD;
  metadata.comp_profile = AACENC_METADATA_DRC_FILMLIGHT;
  metadata.drc_TargetRefLevel = -(23 << 16);
  metadata.comp_TargetRefLevel = -(20 << 16);
  metadata.prog_ref_level_present = 1;
  metadata.prog_ref_level = -(18 << 16);
  metadata.PCE_mixdown_idx_present = 1;
  metadata.ETSI_DmxLvl_present = 1;
  metadata.centerMixLevel = 2;
  metadata.surroundMixLevel = 5;
  metadata.dolbySurroundMode = 2;
  metadata.drcPresentationMode = 1;
  metadata.ExtMetaData.extAncDataEnable = 1;
  metadata.ExtMetaData.extDownmixLevelEnable = 1;
  metadata.ExtMetaData.extDownmixLevel_A = 3;
  metadata.ExtMetaData.extDownmixLevel_B = 4;
  metadata.ExtMetaData.dmxGainEnable = 1;
  metadata.ExtMetaData.dmxGain5 = -(4 << 16);
  metadata.ExtMetaData.dmxGain2 = -(2 << 16);
  metadata.ExtMetaData.lfeDmxEnable = 1;
  metadata.ExtMetaData.lfeDmxLevel = 6;
  return metadata;
}

class MetadataEncoderHandle {
 public:
  explicit MetadataEncoderHandle(UINT max_channels = 8) {
    EXPECT_EQ(FDK_MetadataEnc_Open(&handle_, max_channels), METADATA_OK);
    EXPECT_NE(handle_, nullptr);
  }

  ~MetadataEncoderHandle() {
    if (handle_ != nullptr) {
      EXPECT_EQ(FDK_MetadataEnc_Close(&handle_), METADATA_OK);
    }
  }

  HANDLE_FDK_METADATA_ENCODER get() const { return handle_; }

 private:
  HANDLE_FDK_METADATA_ENCODER handle_ = nullptr;
};

}  // namespace

TEST(MetadataMainLifecycleTest, OpenCloseAndGetDelayValidateArguments) {
  HANDLE_FDK_METADATA_ENCODER handle = nullptr;

  EXPECT_EQ(FDK_MetadataEnc_Open(nullptr, 2), METADATA_INVALID_HANDLE);
  EXPECT_EQ(FDK_MetadataEnc_GetDelay(nullptr), 0);
  EXPECT_EQ(FDK_MetadataEnc_Close(nullptr), METADATA_INVALID_HANDLE);
  EXPECT_EQ(FDK_MetadataEnc_Close(&handle), METADATA_OK);

  ASSERT_EQ(FDK_MetadataEnc_Open(&handle, 2), METADATA_OK);
  ASSERT_NE(handle, nullptr);
  EXPECT_EQ(FDK_MetadataEnc_GetDelay(handle), 0);

  EXPECT_EQ(FDK_MetadataEnc_Close(&handle), METADATA_OK);
  EXPECT_EQ(handle, nullptr);
}

TEST(MetadataMainInitTest, RejectsInvalidHandleAndUnsupportedConfigurations) {
  MetadataEncoderHandle handle(2);

  EXPECT_EQ(FDK_MetadataEnc_Init(nullptr, 0, 0, 0, kFrameLength, kSampleRate, 2,
                                 MODE_2, CH_ORDER_MPEG),
            METADATA_INVALID_HANDLE);
  EXPECT_EQ(FDK_MetadataEnc_Init(handle.get(), 0, 0, 0, kFrameLength,
                                 kSampleRate, 3, MODE_2, CH_ORDER_MPEG),
            METADATA_INIT_ERROR);
  EXPECT_EQ(FDK_MetadataEnc_Init(handle.get(), 0, 0, 0, 4096, kSampleRate, 2,
                                 MODE_2, CH_ORDER_MPEG),
            METADATA_INIT_ERROR);
  EXPECT_EQ(FDK_MetadataEnc_Init(handle.get(), 0, 0, kFrameLength * 5,
                                 kFrameLength, kSampleRate, 2, MODE_2,
                                 CH_ORDER_MPEG),
            METADATA_INIT_ERROR);
}

TEST(MetadataMainInitTest, StoresComputedAudioDelayAndInitializesCompressor) {
  MetadataEncoderHandle handle;

  ASSERT_EQ(FDK_MetadataEnc_Init(handle.get(), 1, 2, 2500, 1024, kSampleRate, 2,
                                 MODE_2, CH_ORDER_WAV),
            METADATA_OK);
  EXPECT_EQ(FDK_MetadataEnc_GetDelay(handle.get()), 572);
}

TEST(MetadataMainProcessTest, MetadataModeZeroProducesNoExtensionsOrMatrixMixdown) {
  MetadataEncoderHandle handle;
  auto samples = MakePlanarRampSamples(2, kFrameLength, 10);
  const auto original = samples;
  AACENC_EXT_PAYLOAD* payloads = nullptr;
  UINT extension_count = 99;
  INT matrix_mixdown_idx = 99;

  ASSERT_EQ(FDK_MetadataEnc_Init(handle.get(), 1, 0, kFrameLength, kFrameLength,
                                 kSampleRate, 2, MODE_2, CH_ORDER_MPEG),
            METADATA_OK);
  ASSERT_EQ(FDK_MetadataEnc_Process(handle.get(), samples.data(), kFrameLength,
                                    2 * kFrameLength, nullptr, &payloads,
                                    &extension_count, &matrix_mixdown_idx),
            METADATA_OK);

  EXPECT_EQ(extension_count, 0u);
  EXPECT_EQ(matrix_mixdown_idx, -1);
  EXPECT_EQ(samples, original);
}

TEST(MetadataMainProcessTest, EmitsDynamicRangeAndEtsiPayloadsWithMatrixMixdown) {
  MetadataEncoderHandle handle;
  auto samples = MakePlanarRampSamples(2, kFrameLength, 100);
  AACENC_MetaData metadata = MakeMetadataTemplate();
  AACENC_EXT_PAYLOAD* payloads = nullptr;
  UINT extension_count = 0;
  INT matrix_mixdown_idx = -1;

  metadata.comp_profile = AACENC_METADATA_DRC_NOT_PRESENT;
  metadata.ETSI_DmxLvl_present = 0;
  metadata.ExtMetaData.extAncDataEnable = 0;

  ASSERT_EQ(FDK_MetadataEnc_Init(handle.get(), 1, 2, kFrameLength, kFrameLength,
                                 kSampleRate, 2, MODE_2, CH_ORDER_MPEG),
            METADATA_OK);
  ASSERT_EQ(FDK_MetadataEnc_Process(handle.get(), samples.data(), kFrameLength,
                                    2 * kFrameLength, &metadata, &payloads,
                                    &extension_count, &matrix_mixdown_idx),
            METADATA_OK);

  ASSERT_NE(payloads, nullptr);
  EXPECT_EQ(extension_count, 2u);
  EXPECT_EQ(matrix_mixdown_idx, 2);
  EXPECT_EQ(payloads[0].dataType, EXT_DYNAMIC_RANGE);
  EXPECT_GT(payloads[0].dataSize, 0u);
  EXPECT_EQ(payloads[0].associatedChElement, -1);
  EXPECT_EQ(payloads[1].dataType, EXT_DATA_ELEMENT);
  EXPECT_GT(payloads[1].dataSize, 0u);
  EXPECT_EQ(payloads[1].associatedChElement, -1);
}

TEST(MetadataMainProcessTest, FinalizeWritesOneDefaultMetadataFrameAfterDisable) {
  MetadataEncoderHandle handle;
  auto samples = MakePlanarRampSamples(2, kFrameLength, 200);
  AACENC_MetaData metadata = MakeMetadataTemplate();
  AACENC_EXT_PAYLOAD* payloads = nullptr;
  UINT extension_count = 0;
  INT matrix_mixdown_idx = -1;

  ASSERT_EQ(FDK_MetadataEnc_Init(handle.get(), 1, 1, kFrameLength, kFrameLength,
                                 kSampleRate, 2, MODE_2, CH_ORDER_MPEG),
            METADATA_OK);
  ASSERT_EQ(FDK_MetadataEnc_Process(handle.get(), samples.data(), kFrameLength,
                                    2 * kFrameLength, &metadata, &payloads,
                                    &extension_count, &matrix_mixdown_idx),
            METADATA_OK);
  EXPECT_EQ(extension_count, 1u);

  ASSERT_EQ(FDK_MetadataEnc_Init(handle.get(), 0, 0, kFrameLength, kFrameLength,
                                 kSampleRate, 2, MODE_2, CH_ORDER_MPEG),
            METADATA_OK);

  ASSERT_EQ(FDK_MetadataEnc_Process(handle.get(), samples.data(), kFrameLength,
                                    2 * kFrameLength, nullptr, &payloads,
                                    &extension_count, &matrix_mixdown_idx),
            METADATA_OK);
  EXPECT_EQ(extension_count, 1u);
  EXPECT_EQ(payloads[0].dataType, EXT_DYNAMIC_RANGE);

  ASSERT_EQ(FDK_MetadataEnc_Process(handle.get(), samples.data(), kFrameLength,
                                    2 * kFrameLength, nullptr, &payloads,
                                    &extension_count, &matrix_mixdown_idx),
            METADATA_OK);
  EXPECT_EQ(extension_count, 0u);
}

TEST(MetadataMainProcessTest, CompensatesAudioDelayAcrossConsecutiveFrames) {
  MetadataEncoderHandle handle;
  auto first_frame = MakePlanarRampSamples(2, 1024, 0);
  auto second_frame = MakePlanarRampSamples(2, 1024, 5000);
  AACENC_EXT_PAYLOAD* payloads = nullptr;
  UINT extension_count = 0;
  INT matrix_mixdown_idx = -1;

  ASSERT_EQ(FDK_MetadataEnc_Init(handle.get(), 1, 0, 2500, 1024, kSampleRate, 2,
                                 MODE_2, CH_ORDER_MPEG),
            METADATA_OK);

  ASSERT_EQ(FDK_MetadataEnc_Process(handle.get(), first_frame.data(), 1024,
                                    2 * 1024, nullptr, &payloads,
                                    &extension_count, &matrix_mixdown_idx),
            METADATA_OK);
  EXPECT_TRUE(std::all_of(first_frame.begin(), first_frame.begin() + 572,
                          [](INT_PCM sample) { return sample == 0; }));
  EXPECT_EQ(first_frame[572], 0);
  EXPECT_EQ(first_frame[1023], 451);
  EXPECT_TRUE(std::all_of(first_frame.begin() + 1024,
                          first_frame.begin() + 1024 + 572,
                          [](INT_PCM sample) { return sample == 0; }));
  EXPECT_EQ(first_frame[1024 + 572], 1000);
  EXPECT_EQ(first_frame[2047], 1451);

  ASSERT_EQ(FDK_MetadataEnc_Process(handle.get(), second_frame.data(), 1024,
                                    2 * 1024, nullptr, &payloads,
                                    &extension_count, &matrix_mixdown_idx),
            METADATA_OK);
  EXPECT_EQ(second_frame[0], 452);
  EXPECT_EQ(second_frame[571], 1023);
  EXPECT_EQ(second_frame[572], 5000);
  EXPECT_EQ(second_frame[1023], 5451);
  EXPECT_EQ(second_frame[1024], 1452);
  EXPECT_EQ(second_frame[1024 + 571], 2023);
  EXPECT_EQ(second_frame[1024 + 572], 6000);
  EXPECT_EQ(second_frame[2047], 6451);
}
