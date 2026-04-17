#include <gtest/gtest.h>

#include "sac_dec.h"
#include "syslib_channelMapDescr.h"

namespace {

SPATIAL_DEC_CONFIG MakeDecoderConfig(CFG_EXTENT mode,
                                     CFG_RESTRICTION restriction) {
  SPATIAL_DEC_CONFIG config = {};
  config.decoderLevel = DECODER_LEVEL_0;
  config.decoderMode = mode;
  config.maxNumOutputChannels = restriction;
  config.binauralMode = BINAURAL_NONE;
  return config;
}

TEST(SpatialDecCompareSpatialSpecificConfigHeaderTest, DetectsEqualAndUnequalConfigs) {
  SPATIAL_SPECIFIC_CONFIG lhs = {};
  SPATIAL_SPECIFIC_CONFIG rhs = {};

  EXPECT_EQ(FDK_SpatialDecCompareSpatialSpecificConfigHeader(&lhs, &rhs), MPS_OK);

  rhs.treeConfig = SPATIALDEC_MODE_RSVD7;
  EXPECT_EQ(FDK_SpatialDecCompareSpatialSpecificConfigHeader(&lhs, &rhs),
            MPS_UNEQUAL_SSC);
}

TEST(FDKSpatialDecOpenTest, RejectsUnsupportedDecoderLevel) {
  SPATIAL_DEC_CONFIG config = MakeDecoderConfig(EXT_HQ_ONLY, OUTPUT_CHANNELS_DEFAULT);
  config.decoderLevel = DECODER_LEVEL_6;

  EXPECT_EQ(FDK_SpatialDecOpen(&config, 0), nullptr);
}

TEST(FDKSpatialDecOpenTest, OpensAndClosesHighQualityAndLowPowerInstances) {
  SPATIAL_DEC_CONFIG config = MakeDecoderConfig(EXT_HQ_ONLY, OUTPUT_CHANNELS_2_0);

  spatialDec* hqDecoder = FDK_SpatialDecOpen(&config, 0);
  ASSERT_NE(hqDecoder, nullptr);
  EXPECT_EQ(hqDecoder->createParams.maxNumOutputChannels, 2);
  EXPECT_EQ(hqDecoder->partiallyComplex, 0);
  EXPECT_NE(hqDecoder->smoothState, nullptr);
  EXPECT_NE(hqDecoder->apDecor, nullptr);
  FDK_SpatialDecClose(hqDecoder);

  config.decoderMode = EXT_LP_ONLY;
  config.maxNumOutputChannels = OUTPUT_CHANNELS_DEFAULT;

  spatialDec* lpDecoder = FDK_SpatialDecOpen(&config, 0);
  ASSERT_NE(lpDecoder, nullptr);
  EXPECT_EQ(lpDecoder->createParams.maxNumOutputChannels, 2);
  EXPECT_EQ(lpDecoder->partiallyComplex, 1);
  EXPECT_NE(lpDecoder->hybridAnalysis, nullptr);
  EXPECT_NE(lpDecoder->hybridSynthesis, nullptr);
  FDK_SpatialDecClose(lpDecoder);

  FDK_SpatialDecClose(nullptr);
}

TEST(SpatialDecInitParserContextTest, ClearsPreviousParameterCachesForOpenDecoder) {
  SPATIAL_DEC_CONFIG config = MakeDecoderConfig(EXT_HQ_ONLY, OUTPUT_CHANNELS_DEFAULT);
  spatialDec* decoder = FDK_SpatialDecOpen(&config, 0);
  ASSERT_NE(decoder, nullptr);

  decoder->ottCLDidxPrev[0][0] = 3;
  decoder->ottICCidxPrev[0][1] = 4;
  decoder->cmpOttCLDidxPrev[0][2] = 5;
  decoder->cmpOttICCidxPrev[0][3] = 6;
  decoder->arbdmxGainIdxPrev[0][4] = 7;
  decoder->cmpArbdmxGainIdxPrev[0][5] = 8;

  SpatialDecInitParserContext(decoder);

  EXPECT_EQ(decoder->ottCLDidxPrev[0][0], 0);
  EXPECT_EQ(decoder->ottICCidxPrev[0][1], 0);
  EXPECT_EQ(decoder->cmpOttCLDidxPrev[0][2], 0);
  EXPECT_EQ(decoder->cmpOttICCidxPrev[0][3], 0);
  EXPECT_EQ(decoder->arbdmxGainIdxPrev[0][4], 0);
  EXPECT_EQ(decoder->cmpArbdmxGainIdxPrev[0][5], 0);

  FDK_SpatialDecClose(decoder);
}

TEST(SpatialDecChannelPropertiesTest, FillsDefaultAndTreeSpecificChannelLayouts) {
  FDK_channelMapDescr mapDescr = {};
  AUDIO_CHANNEL_TYPE channelType[2] = {};
  UCHAR channelIndices[2] = {};
  spatialDec decoder = {};

  SpatialDecChannelProperties(nullptr, channelType, channelIndices, &mapDescr);

  decoder.numOutputChannelsAT = 1;
  decoder.treeConfig = SPATIALDEC_MODE_RSVD7;
  SpatialDecChannelProperties(&decoder, channelType, channelIndices, &mapDescr);
  EXPECT_EQ(channelType[0], ACT_FRONT);
  EXPECT_EQ(channelIndices[0], 0);

  decoder.numOutputChannelsAT = 2;
  SpatialDecChannelProperties(&decoder, channelType, channelIndices, &mapDescr);
  EXPECT_EQ(channelType[0], ACT_FRONT);
  EXPECT_EQ(channelIndices[0], 0);
  EXPECT_EQ(channelType[1], ACT_FRONT);
  EXPECT_EQ(channelIndices[1], 1);
}

}  // namespace
