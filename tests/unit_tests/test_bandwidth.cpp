#include <gtest/gtest.h>

#include "bandwidth.h"

namespace {

CHANNEL_MAPPING MakeChannelMapping(INT nChannelsEff) {
  CHANNEL_MAPPING mapping = {};
  mapping.nChannelsEff = nChannelsEff;
  return mapping;
}

void ExpectBandwidth(INT proposedBandWidth, INT bitrate,
                     AACENC_BITRATE_MODE bitrateMode, INT sampleRate,
                     INT frameLength, const CHANNEL_MAPPING& mapping,
                     CHANNEL_MODE encoderMode,
                     AAC_ENCODER_ERROR expectedError, INT expectedBandwidth) {
  INT bandWidth = -999;

  EXPECT_EQ(FDKaacEnc_DetermineBandWidth(proposedBandWidth, bitrate, bitrateMode,
                                         sampleRate, frameLength, &mapping,
                                         encoderMode, &bandWidth),
            expectedError);
  EXPECT_EQ(bandWidth, expectedBandwidth);
}

}  // namespace

TEST(BandwidthTest, VbrUsesProposedBandwidthWhenProvided) {
  const CHANNEL_MAPPING mapping = MakeChannelMapping(1);

  ExpectBandwidth(12345, 64000, AACENC_BR_MODE_VBR_3, 48000, 1024, mapping,
                  MODE_1, AAC_ENC_OK, 12345);
}

TEST(BandwidthTest, VbrUsesMonoTableForSingleChannelMode) {
  const CHANNEL_MAPPING mapping = MakeChannelMapping(1);

  ExpectBandwidth(0, 64000, AACENC_BR_MODE_VBR_4, 48000, 1024, mapping, MODE_1,
                  AAC_ENC_OK, 16500);
}

TEST(BandwidthTest, VbrUsesMultiChannelTableForStereoMode) {
  const CHANNEL_MAPPING mapping = MakeChannelMapping(2);

  ExpectBandwidth(0, 128000, AACENC_BR_MODE_VBR_5, 48000, 1024, mapping,
                  MODE_2, AAC_ENC_OK, 19293);
}

TEST(BandwidthTest, VbrRejectsUnsupportedChannelMode) {
  const CHANNEL_MAPPING mapping = MakeChannelMapping(1);
  INT bandWidth = -999;

  EXPECT_EQ(FDKaacEnc_DetermineBandWidth(0, 64000, AACENC_BR_MODE_VBR_1, 48000,
                                         1024, &mapping,
                                         static_cast<CHANNEL_MODE>(-1),
                                         &bandWidth),
            AAC_ENC_UNSUPPORTED_CHANNELCONFIG);
}

TEST(BandwidthTest, CbrClampsProposedBandwidthToNyquist) {
  const CHANNEL_MAPPING mapping = MakeChannelMapping(1);

  ExpectBandwidth(30000, 64000, AACENC_BR_MODE_CBR, 32000, 1024, mapping,
                  MODE_1, AAC_ENC_OK, 16000);
}

TEST(BandwidthTest, CbrUsesLongFrameMonoBandwidthTable) {
  const CHANNEL_MAPPING mapping = MakeChannelMapping(1);

  ExpectBandwidth(0, 20000, AACENC_BR_MODE_CBR, 44100, 1024, mapping, MODE_1,
                  AAC_ENC_OK, 6900);
}

TEST(BandwidthTest, CbrUsesLongFrameStereoBandwidthTable) {
  const CHANNEL_MAPPING mapping = MakeChannelMapping(2);

  ExpectBandwidth(0, 40000, AACENC_BR_MODE_CBR, 44100, 1024, mapping, MODE_2,
                  AAC_ENC_OK, 9640);
}

TEST(BandwidthTest, CbrUsesLd22050FamilyTableForSixteenKilohertz) {
  const CHANNEL_MAPPING mapping = MakeChannelMapping(1);

  ExpectBandwidth(0, 16000, AACENC_BR_MODE_CBR, 16000, 128, mapping, MODE_1,
                  AAC_ENC_OK, 3300);
}

TEST(BandwidthTest, CbrUsesLd24000TableForTwentyFourKilohertz) {
  const CHANNEL_MAPPING mapping = MakeChannelMapping(1);

  ExpectBandwidth(0, 16000, AACENC_BR_MODE_CBR, 24000, 128, mapping, MODE_1,
                  AAC_ENC_OK, 2200);
}

TEST(BandwidthTest, CbrUsesLd32000TableForThirtyTwoKilohertz) {
  const CHANNEL_MAPPING mapping = MakeChannelMapping(1);

  ExpectBandwidth(0, 32000, AACENC_BR_MODE_CBR, 32000, 128, mapping, MODE_1,
                  AAC_ENC_OK, 8400);
}

TEST(BandwidthTest, CbrUsesLd44100TableForFortyFourPointOneKilohertz) {
  const CHANNEL_MAPPING mapping = MakeChannelMapping(1);

  ExpectBandwidth(0, 40000, AACENC_BR_MODE_CBR, 44100, 128, mapping, MODE_1,
                  AAC_ENC_OK, 7400);
}

TEST(BandwidthTest, CbrUsesLd48000FamilyTableForNinetySixKilohertz) {
  const CHANNEL_MAPPING mapping = MakeChannelMapping(1);

  ExpectBandwidth(0, 40000, AACENC_BR_MODE_CBR, 96000, 128, mapping, MODE_1,
                  AAC_ENC_OK, 7400);
}

TEST(BandwidthTest, CbrFallsBackToSixteenKilohertzForLdBitrateOutsideTables) {
  const CHANNEL_MAPPING mapping = MakeChannelMapping(1);

  ExpectBandwidth(0, 600000, AACENC_BR_MODE_CBR, 24000, 128, mapping, MODE_1,
                  AAC_ENC_OK, 12000);
}

TEST(BandwidthTest, CbrReportsInvalidChannelBitrateForUnsupportedLongFrameRange) {
  const CHANNEL_MAPPING mapping = MakeChannelMapping(1);

  ExpectBandwidth(0, 600000, AACENC_BR_MODE_CBR, 44100, 1024, mapping, MODE_1,
                  AAC_ENC_INVALID_CHANNEL_BITRATE, -1);
}

TEST(BandwidthTest, CbrRejectsUnsupportedChannelMode) {
  const CHANNEL_MAPPING mapping = MakeChannelMapping(1);
  INT bandWidth = -999;

  EXPECT_EQ(FDKaacEnc_DetermineBandWidth(0, 64000, AACENC_BR_MODE_CBR, 48000,
                                         1024, &mapping,
                                         static_cast<CHANNEL_MODE>(-1),
                                         &bandWidth),
            AAC_ENC_UNSUPPORTED_CHANNELCONFIG);
}

TEST(BandwidthTest, RejectsUnsupportedBitrateMode) {
  const CHANNEL_MAPPING mapping = MakeChannelMapping(1);

  ExpectBandwidth(0, 64000, static_cast<AACENC_BITRATE_MODE>(99), 48000, 1024,
                  mapping, MODE_1, AAC_ENC_UNSUPPORTED_BITRATE_MODE, 0);
}
