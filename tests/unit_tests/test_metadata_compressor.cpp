#include <array>
#include <vector>

#include <gtest/gtest.h>

#include "metadata_compressor.h"

namespace {

constexpr INT kBlockLength = 32;
constexpr UINT kSampleRate = 48000;
constexpr size_t kMaxChannels = 8;

std::vector<INT_PCM> MakePlanarSamples(
    const std::array<INT_PCM, kMaxChannels>& amplitudes) {
  std::vector<INT_PCM> samples(kMaxChannels * kBlockLength, 0);

  for (size_t channel = 0; channel < amplitudes.size(); ++channel) {
    for (INT sample = 0; sample < kBlockLength; ++sample) {
      samples[channel * kBlockLength + sample] =
          (sample % 2 == 0) ? amplitudes[channel] : -amplitudes[channel];
    }
  }

  return samples;
}

class MetadataCompressorTest : public ::testing::Test {
 protected:
  void SetUp() override {
    ASSERT_EQ(FDK_DRC_Generator_Open(&handle_), 0);
    ASSERT_NE(handle_, nullptr);
  }

  void TearDown() override {
    ASSERT_EQ(FDK_DRC_Generator_Close(&handle_), 0);
    EXPECT_EQ(handle_, nullptr);
  }

  HDRC_COMP handle_ = nullptr;
};

TEST(MetadataCompressorLifecycleTest, OpenAndCloseValidatePointerArguments) {
  HDRC_COMP handle = nullptr;

  EXPECT_EQ(FDK_DRC_Generator_Open(nullptr), -1);
  EXPECT_EQ(FDK_DRC_Generator_Close(nullptr), -1);
  EXPECT_EQ(FDK_DRC_Generator_Close(&handle), 0);
  EXPECT_EQ(handle, nullptr);
}

TEST_F(MetadataCompressorTest, InitializeSupportsAllMappedChannelModes) {
  const std::array<CHANNEL_MODE, 11> modes = {
      MODE_1,          MODE_2,        MODE_1_2,        MODE_1_2_1,
      MODE_1_2_2,      MODE_1_2_2_1,  MODE_1_2_2_2_1, MODE_7_1_FRONT_CENTER,
      MODE_7_1_BACK,   MODE_7_1_REAR_SURROUND,         MODE_6_1};

  for (CHANNEL_MODE mode : modes) {
    SCOPED_TRACE(::testing::Message() << "mode=" << static_cast<int>(mode));
    EXPECT_EQ(FDK_DRC_Generator_Initialize(handle_, DRC_FILMSTANDARD,
                                           DRC_MUSICLIGHT, kBlockLength,
                                           kSampleRate, mode, CH_ORDER_MPEG, 0),
              0);
  }

  EXPECT_EQ(FDK_DRC_Generator_Initialize(handle_, DRC_FILMLIGHT, DRC_SPEECH,
                                         kBlockLength, kSampleRate,
                                         MODE_7_1_TOP_FRONT, CH_ORDER_WAV, 1),
            0);
}

TEST_F(MetadataCompressorTest,
       SetDrcProfileAcceptsDefinedProfilesAndRejectsUnknownValues) {
  const std::array<DRC_PROFILE, 7> profiles = {
      DRC_NONE,         DRC_FILMSTANDARD, DRC_FILMLIGHT, DRC_MUSICSTANDARD,
      DRC_MUSICLIGHT,   DRC_SPEECH,       DRC_DELAY_TEST};

  ASSERT_EQ(FDK_DRC_Generator_Initialize(handle_, DRC_FILMSTANDARD,
                                         DRC_FILMSTANDARD, kBlockLength,
                                         kSampleRate, MODE_2, CH_ORDER_MPEG, 0),
            0);

  for (DRC_PROFILE profile : profiles) {
    SCOPED_TRACE(::testing::Message()
                 << "profile=" << static_cast<int>(profile));
    EXPECT_EQ(FDK_DRC_Generator_setDrcProfile(handle_, profile, profile), 0);
    EXPECT_EQ(FDK_DRC_Generator_getDrcProfile(handle_), profile);
    EXPECT_EQ(FDK_DRC_Generator_getCompProfile(handle_), profile);
  }

  EXPECT_EQ(FDK_DRC_Generator_setDrcProfile(handle_, DRC_NOT_PRESENT,
                                            DRC_FILMSTANDARD),
            0);
  EXPECT_EQ(FDK_DRC_Generator_getDrcProfile(handle_), DRC_NOT_PRESENT);

  EXPECT_EQ(FDK_DRC_Generator_setDrcProfile(
                handle_, static_cast<DRC_PROFILE>(99), DRC_FILMSTANDARD),
            -1);
}

TEST_F(MetadataCompressorTest,
       CalcWithCompressionDisabledKeepsSilentSamplesAtZeroGain) {
  int dynrng = 123;
  int compr = 456;
  std::vector<INT_PCM> samples(kMaxChannels * kBlockLength, 0);

  ASSERT_EQ(FDK_DRC_Generator_Initialize(handle_, DRC_NONE, DRC_NONE,
                                         kBlockLength, kSampleRate, MODE_2,
                                         CH_ORDER_MPEG, 0),
            0);

  EXPECT_EQ(FDK_DRC_Generator_Calc(handle_, samples.data(), kBlockLength, -31,
                                   -31, -31, FL2FXCONST_DBL(0.0f),
                                   FL2FXCONST_DBL(0.0f), FL2FXCONST_DBL(0.0f),
                                   FL2FXCONST_DBL(0.0f), FL2FXCONST_DBL(0.0f),
                                   0, 0, &dynrng, &compr),
            0);
  EXPECT_EQ(dynrng, 0);
  EXPECT_EQ(compr, 0);
}

TEST_F(MetadataCompressorTest,
       CalcWithoutWeightingUsesLimiterForLoudSignalsEvenWithoutCompression) {
  int dynrng = 0;
  int compr = 0;
  const auto samples = MakePlanarSamples(
      {28000, 28000, 22000, 4000, 18000, 18000, 0, 0});

  ASSERT_EQ(FDK_DRC_Generator_Initialize(handle_, DRC_NONE, DRC_NONE,
                                         kBlockLength, kSampleRate,
                                         MODE_1_2_2_1, CH_ORDER_MPEG, 0),
            0);

  EXPECT_EQ(FDK_DRC_Generator_Calc(handle_, samples.data(), kBlockLength, -31,
                                   -31, -31, FL2FXCONST_DBL(0.707f),
                                   FL2FXCONST_DBL(0.707f), FL2FXCONST_DBL(0.0f),
                                   FL2FXCONST_DBL(0.0f), FL2FXCONST_DBL(0.5f),
                                   0, 0, &dynrng, &compr),
            0);
  EXPECT_LT(dynrng, 0);
  EXPECT_LT(compr, 0);
}

TEST_F(MetadataCompressorTest,
       CalcWithWeightingRelaxesGainAfterALoudBlockIsFollowedBySilence) {
  int loudDynrng = 0;
  int loudCompr = 0;
  int quietDynrng = 0;
  int quietCompr = 0;
  const auto loudSamples = MakePlanarSamples(
      {24000, 22000, 18000, 2000, 16000, 14000, 0, 0});
  std::vector<INT_PCM> silentSamples(kMaxChannels * kBlockLength, 0);

  ASSERT_EQ(FDK_DRC_Generator_Initialize(handle_, DRC_FILMSTANDARD,
                                         DRC_MUSICLIGHT, kBlockLength,
                                         kSampleRate, MODE_1_2_2_1,
                                         CH_ORDER_WAV, 1),
            0);

  ASSERT_EQ(FDK_DRC_Generator_Calc(handle_, loudSamples.data(), kBlockLength,
                                   -31, -31, -31, FL2FXCONST_DBL(0.707f),
                                   FL2FXCONST_DBL(0.707f), FL2FXCONST_DBL(0.0f),
                                   FL2FXCONST_DBL(0.0f), FL2FXCONST_DBL(0.5f),
                                   0, 0, &loudDynrng, &loudCompr),
            0);
  EXPECT_LT(loudDynrng, 0);
  EXPECT_LT(loudCompr, 0);

  ASSERT_EQ(FDK_DRC_Generator_Calc(handle_, silentSamples.data(), kBlockLength,
                                   -31, -31, -31, FL2FXCONST_DBL(0.707f),
                                   FL2FXCONST_DBL(0.707f), FL2FXCONST_DBL(0.0f),
                                   FL2FXCONST_DBL(0.0f), FL2FXCONST_DBL(0.5f),
                                   0, 0, &quietDynrng, &quietCompr),
            0);
  EXPECT_GE(quietDynrng, loudDynrng);
  EXPECT_GE(quietCompr, loudCompr);
}

}  // namespace
