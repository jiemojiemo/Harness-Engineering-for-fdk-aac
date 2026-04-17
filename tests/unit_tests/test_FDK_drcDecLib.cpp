#include <array>

#include <gtest/gtest.h>

#include "FDK_drcDecLib.h"
#include "drcDec_selectionProcess.h"

namespace {

constexpr int kFrameSize = 256;
constexpr int kSampleRate = 48000;
constexpr int kBaseChannels = 2;

class DrcDecLibTest : public ::testing::Test {
 protected:
  void TearDown() override {
    if (handle_ != nullptr) {
      EXPECT_EQ(FDK_drcDec_Close(&handle_), DRC_DEC_OK);
    }
  }

  void Open(DRC_DEC_FUNCTIONAL_RANGE range) {
    ASSERT_EQ(FDK_drcDec_Open(&handle_, range), DRC_DEC_OK);
    ASSERT_NE(handle_, nullptr);
  }

  void OpenInitialized(DRC_DEC_FUNCTIONAL_RANGE range) {
    Open(range);
    ASSERT_EQ(FDK_drcDec_SetCodecMode(handle_, DRC_DEC_MPEG_D_USAC),
              DRC_DEC_OK);
    ASSERT_EQ(FDK_drcDec_Init(handle_, kFrameSize, kSampleRate, kBaseChannels),
              DRC_DEC_OK);
  }

  HANDLE_DRC_DECODER handle_ = nullptr;
};

FDK_BITSTREAM EmptyBitstream() {
  static std::array<UCHAR, 16> buffer = {};
  FDK_BITSTREAM bitstream = {};
  FDKinitBitStream(&bitstream, buffer.data(), buffer.size(), 0, BS_READER);
  return bitstream;
}

TEST_F(DrcDecLibTest, OpenCloseAndInitExposeLifecycleStates) {
  EXPECT_EQ(FDK_drcDec_Close(nullptr), DRC_DEC_OK);
  EXPECT_EQ(FDK_drcDec_Close(&handle_), DRC_DEC_NOT_OPENED);
  EXPECT_EQ(FDK_drcDec_SetCodecMode(nullptr, DRC_DEC_MPEG_D_USAC),
            DRC_DEC_NOT_OPENED);
  EXPECT_EQ(FDK_drcDec_Init(nullptr, kFrameSize, kSampleRate, kBaseChannels),
            DRC_DEC_OK);

  Open(DRC_DEC_ALL);

  EXPECT_EQ(FDK_drcDec_Preprocess(handle_), DRC_DEC_NOT_READY);
  ASSERT_EQ(FDK_drcDec_SetCodecMode(handle_, DRC_DEC_MPEG_D_USAC), DRC_DEC_OK);
  EXPECT_EQ(FDK_drcDec_SetCodecMode(handle_, DRC_DEC_MPEG_4_AAC),
            DRC_DEC_NOT_OK);
  EXPECT_EQ(FDK_drcDec_Init(handle_, 0, kSampleRate, kBaseChannels),
            DRC_DEC_OK);
  EXPECT_EQ(FDK_drcDec_Init(handle_, kFrameSize, kSampleRate, kBaseChannels),
            DRC_DEC_OK);

  EXPECT_NE(FDK_drcDec_GetSelectionProcessOutput(handle_), nullptr);
  EXPECT_EQ(FDK_drcDec_GetSelectionProcessOutput(nullptr), nullptr);

  EXPECT_EQ(FDK_drcDec_Close(&handle_), DRC_DEC_OK);
  EXPECT_EQ(handle_, nullptr);
}

TEST_F(DrcDecLibTest, SetParamRoutesRequestsByFunctionalRange) {
  EXPECT_EQ(FDK_drcDec_SetParam(nullptr, DRC_DEC_BOOST, 0),
            DRC_DEC_NOT_OPENED);

  OpenInitialized(DRC_DEC_ALL);

  EXPECT_EQ(FDK_drcDec_SetParam(handle_, DRC_DEC_BOOST, 0), DRC_DEC_OK);
  EXPECT_EQ(FDK_drcDec_SetParam(handle_, DRC_DEC_COMPRESS, 0), DRC_DEC_OK);
  EXPECT_EQ(FDK_drcDec_SetParam(handle_, DRC_DEC_LOUDNESS_NORMALIZATION_ON, 1),
            DRC_DEC_OK);
  EXPECT_EQ(FDK_drcDec_SetParam(handle_, DRC_DEC_TARGET_LOUDNESS, 0),
            DRC_DEC_OK);
  EXPECT_EQ(FDK_drcDec_SetParam(handle_, DRC_DEC_EFFECT_TYPE, 0), DRC_DEC_OK);
  EXPECT_EQ(FDK_drcDec_SetParam(handle_, DRC_DEC_DOWNMIX_ID, 0), DRC_DEC_OK);
  EXPECT_EQ(FDK_drcDec_SetParam(handle_, DRC_DEC_TARGET_CHANNEL_COUNT_REQUESTED,
                                kBaseChannels),
            DRC_DEC_OK);
  EXPECT_EQ(FDK_drcDec_SetParam(handle_, DRC_DEC_BASE_CHANNEL_COUNT,
                                kBaseChannels),
            DRC_DEC_OK);
  EXPECT_EQ(FDK_drcDec_SetParam(handle_, DRC_DEC_SAMPLE_RATE, kSampleRate),
            DRC_DEC_OK);
  EXPECT_EQ(FDK_drcDec_SetParam(handle_, DRC_DEC_FRAME_SIZE, kFrameSize),
            DRC_DEC_OK);
  EXPECT_EQ(FDK_drcDec_SetParam(handle_, DRC_DEC_ALBUM_MODE, 0), DRC_DEC_OK);
  EXPECT_EQ(FDK_drcDec_SetParam(
                handle_, static_cast<DRC_DEC_USERPARAM>(999), 0),
            DRC_DEC_INVALID_PARAM);

  EXPECT_EQ(FDK_drcDec_GetParam(nullptr, DRC_DEC_BOOST), DRC_DEC_NOT_OPENED);
  EXPECT_EQ(FDK_drcDec_GetParam(handle_, DRC_DEC_BOOST), 0);
  EXPECT_EQ(FDK_drcDec_GetParam(handle_, DRC_DEC_COMPRESS), 0);
  EXPECT_EQ(FDK_drcDec_GetParam(handle_, DRC_DEC_IS_ACTIVE), 0);
  EXPECT_EQ(FDK_drcDec_GetParam(handle_, DRC_DEC_TARGET_CHANNEL_COUNT_SELECTED),
            0);
  EXPECT_EQ(FDK_drcDec_GetParam(handle_, DRC_DEC_OUTPUT_LOUDNESS),
            DRC_DEC_LOUDNESS_NOT_PRESENT);
  EXPECT_EQ(FDK_drcDec_GetParam(handle_, DRC_DEC_IS_MULTIBAND_DRC_1), 0);
  EXPECT_EQ(FDK_drcDec_GetParam(handle_, DRC_DEC_IS_MULTIBAND_DRC_2), 0);
  EXPECT_EQ(FDK_drcDec_GetParam(handle_,
                                static_cast<DRC_DEC_USERPARAM>(999)),
            0);
}

TEST_F(DrcDecLibTest, FunctionalRangeRejectsUnsupportedParameters) {
  OpenInitialized(DRC_DEC_GAIN);
  EXPECT_EQ(FDK_drcDec_SetParam(handle_, DRC_DEC_BOOST, 0),
            DRC_DEC_INVALID_PARAM);
  EXPECT_EQ(FDK_drcDec_SetParam(handle_, DRC_DEC_SAMPLE_RATE, -1),
            DRC_DEC_PARAM_OUT_OF_RANGE);
  ASSERT_EQ(FDK_drcDec_Close(&handle_), DRC_DEC_OK);

  OpenInitialized(DRC_DEC_SELECTION);
  EXPECT_EQ(FDK_drcDec_SetParam(handle_, DRC_DEC_FRAME_SIZE, kFrameSize),
            DRC_DEC_INVALID_PARAM);
  EXPECT_EQ(FDK_drcDec_Preprocess(handle_), DRC_DEC_NOT_OK);
}

TEST_F(DrcDecLibTest, UnsupportedApisReturnStableResults) {
  OpenInitialized(DRC_DEC_ALL);

  EXPECT_EQ(FDK_drcDec_SetInterfaceParameters(handle_, nullptr),
            DRC_DEC_UNSUPPORTED_FUNCTION);
  EXPECT_EQ(FDK_drcDec_SetSelectionProcessMpeghParameters_simple(
                handle_, 0, 0, nullptr),
            DRC_DEC_UNSUPPORTED_FUNCTION);
  EXPECT_EQ(FDK_drcDec_SetDownmixInstructions(handle_, 0, nullptr, nullptr,
                                              nullptr),
            DRC_DEC_UNSUPPORTED_FUNCTION);
  FDK_drcDec_SetSelectionProcessOutput(handle_, nullptr);

  int available = 123;
  EXPECT_EQ(FDK_drcDec_GetGroupLoudness(nullptr, 0, &available), 0);
}

TEST_F(DrcDecLibTest, ReadFunctionsValidateHandleCodecAndState) {
  FDK_BITSTREAM bitstream = EmptyBitstream();

  EXPECT_EQ(FDK_drcDec_ReadUniDrcConfig(nullptr, &bitstream),
            DRC_DEC_NOT_OPENED);
  EXPECT_EQ(FDK_drcDec_ReadLoudnessInfoSet(nullptr, &bitstream),
            DRC_DEC_NOT_OPENED);
  EXPECT_EQ(FDK_drcDec_ReadUniDrcGain(nullptr, &bitstream),
            DRC_DEC_NOT_OPENED);
  EXPECT_EQ(FDK_drcDec_ReadUniDrc(nullptr, &bitstream), DRC_DEC_NOT_OPENED);

  Open(DRC_DEC_ALL);

  EXPECT_EQ(FDK_drcDec_ReadUniDrcConfig(handle_, &bitstream), DRC_DEC_NOT_OK);
  EXPECT_EQ(FDK_drcDec_ReadLoudnessInfoSet(handle_, &bitstream),
            DRC_DEC_NOT_OK);
  EXPECT_EQ(FDK_drcDec_ReadDownmixInstructions_Box(handle_, &bitstream),
            DRC_DEC_NOT_OK);
  EXPECT_EQ(FDK_drcDec_ReadUniDrcInstructions_Box(handle_, &bitstream),
            DRC_DEC_NOT_OK);
  EXPECT_EQ(FDK_drcDec_ReadUniDrcCoefficients_Box(handle_, &bitstream),
            DRC_DEC_NOT_OK);
  EXPECT_EQ(FDK_drcDec_ReadLoudnessBox(handle_, &bitstream), DRC_DEC_NOT_OK);
  EXPECT_EQ(FDK_drcDec_ReadUniDrcGain(handle_, &bitstream), DRC_DEC_OK);
  EXPECT_EQ(FDK_drcDec_ReadUniDrc(handle_, &bitstream), DRC_DEC_NOT_READY);
}

TEST_F(DrcDecLibTest, ProcessingRequiresGainRangeAndPreparedState) {
  std::array<FIXP_DBL, kFrameSize * kBaseChannels> timeBuffer = {};
  std::array<FIXP_DBL*, kBaseChannels> real = {};
  std::array<FIXP_DBL*, kBaseChannels> imag = {};

  EXPECT_EQ(FDK_drcDec_ProcessTime(nullptr, 0, DRC_DEC_DRC1, 0, 0,
                                   kBaseChannels, timeBuffer.data(),
                                   kFrameSize),
            DRC_DEC_NOT_OPENED);
  EXPECT_EQ(FDK_drcDec_ProcessFreq(nullptr, 0, DRC_DEC_DRC1, 0, 0,
                                   kBaseChannels, 0, real.data(),
                                   imag.data()),
            DRC_DEC_NOT_OPENED);

  OpenInitialized(DRC_DEC_GAIN);

  EXPECT_EQ(FDK_drcDec_ProcessTime(handle_, 0, DRC_DEC_DRC1, 0, 0,
                                   kBaseChannels, timeBuffer.data(),
                                   kFrameSize),
            DRC_DEC_NOT_READY);
  EXPECT_EQ(FDK_drcDec_ProcessFreq(handle_, 0, DRC_DEC_DRC1, 0, 0,
                                   kBaseChannels, 0, real.data(),
                                   imag.data()),
            DRC_DEC_NOT_READY);
}

TEST_F(DrcDecLibTest, ApplyDownmixValidatesShapeAndMixesInPlace) {
  OpenInitialized(DRC_DEC_GAIN);
  auto* output = FDK_drcDec_GetSelectionProcessOutput(handle_);
  ASSERT_NE(output, nullptr);

  std::array<int, 2> reverseIn = {0, 1};
  std::array<int, 1> reverseOut = {0};
  std::array<FIXP_DBL, kFrameSize * kBaseChannels> audio = {};
  int channels = kBaseChannels;

  EXPECT_EQ(FDK_drcDec_ApplyDownmix(handle_, reverseIn.data(),
                                    reverseOut.data(), audio.data(),
                                    &channels),
            DRC_DEC_OK);

  output->downmixMatrixPresent = 1;
  output->baseChannelCount = kBaseChannels;
  output->targetChannelCount = kBaseChannels;
  EXPECT_EQ(FDK_drcDec_ApplyDownmix(handle_, reverseIn.data(),
                                    reverseOut.data(), audio.data(),
                                    &channels),
            DRC_DEC_OK);

  output->baseChannelCount = kBaseChannels;
  output->targetChannelCount = 1;
  channels = 1;
  EXPECT_EQ(FDK_drcDec_ApplyDownmix(handle_, reverseIn.data(),
                                    reverseOut.data(), audio.data(),
                                    &channels),
            DRC_DEC_NOT_OK);

  channels = kBaseChannels;
  EXPECT_EQ(FDK_drcDec_ApplyDownmix(handle_, nullptr, reverseOut.data(),
                                    audio.data(), &channels),
            DRC_DEC_NOT_OK);
  EXPECT_EQ(FDK_drcDec_ApplyDownmix(handle_, reverseIn.data(), nullptr,
                                    audio.data(), &channels),
            DRC_DEC_NOT_OK);
  EXPECT_EQ(FDK_drcDec_ApplyDownmix(handle_, reverseIn.data(),
                                    reverseOut.data(), nullptr, &channels),
            DRC_DEC_NOT_OK);

  output->baseChannelCount = 9;
  EXPECT_EQ(FDK_drcDec_ApplyDownmix(handle_, reverseIn.data(),
                                    reverseOut.data(), audio.data(),
                                    &channels),
            DRC_DEC_NOT_OK);

  output->baseChannelCount = kBaseChannels;
  output->targetChannelCount = 1;
  output->downmixMatrix[0][0] = FL2FXCONST_DBL(0.25f);
  output->downmixMatrix[1][0] = FL2FXCONST_DBL(0.25f);
  for (int i = 0; i < kFrameSize; ++i) {
    audio[i] = FL2FXCONST_DBL(0.25f);
    audio[kFrameSize + i] = FL2FXCONST_DBL(0.25f);
  }
  channels = kBaseChannels;

  EXPECT_EQ(FDK_drcDec_ApplyDownmix(handle_, reverseIn.data(),
                                    reverseOut.data(), audio.data(),
                                    &channels),
            DRC_DEC_OK);
  EXPECT_EQ(channels, 1);
  for (int i = 0; i < kFrameSize; ++i) {
    EXPECT_NE(audio[i], 0);
    EXPECT_EQ(audio[kFrameSize + i], 0);
  }
}

TEST(DrcDecLibInfoTest, GetLibInfoRejectsInvalidTablesAndFillsFreeSlot) {
  EXPECT_EQ(FDK_drcDec_GetLibInfo(nullptr), DRC_DEC_INVALID_PARAM);

  std::array<LIB_INFO, FDK_MODULE_LAST> fullInfo = {};
  for (int i = 0; i < FDK_MODULE_LAST; ++i) {
    fullInfo[i].module_id = FDK_TOOLS;
  }
  EXPECT_EQ(FDK_drcDec_GetLibInfo(fullInfo.data()), DRC_DEC_NOT_OK);

  std::array<LIB_INFO, FDK_MODULE_LAST> info = {};
  info[0].module_id = FDK_TOOLS;
  info[1].module_id = FDK_NONE;

  ASSERT_EQ(FDK_drcDec_GetLibInfo(info.data()), DRC_DEC_OK);
  EXPECT_EQ(info[1].module_id, FDK_UNIDRCDEC);
  EXPECT_NE(info[1].title, nullptr);
  EXPECT_NE(info[1].version, 0U);
}

}
