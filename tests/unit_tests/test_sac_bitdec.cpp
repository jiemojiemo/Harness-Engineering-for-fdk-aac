#include <gtest/gtest.h>

#include "sac_bitdec.h"
#include "sac_dec.h"
#include "sac_rom.h"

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

class SacBitdecFixture : public ::testing::Test {
 protected:
  void SetUp() override {
    SPATIAL_DEC_CONFIG config =
        MakeDecoderConfig(EXT_HQ_ONLY, OUTPUT_CHANNELS_DEFAULT);
    decoder_ = FDK_SpatialDecOpen(&config, 0);
    ASSERT_NE(decoder_, nullptr);
    decoder_->qmfBands = 64;
    decoder_->upmixType = UPMIXTYPE_NORMAL;
  }

  void TearDown() override {
    SpatialDecCloseBsFrame(&frame_);
    FDK_SpatialDecClose(decoder_);
  }

  void PrepareConfig(AUDIO_OBJECT_TYPE codec, UINT syntaxFlags,
                     SPATIALDEC_FREQ_RES freqRes) {
    ASSERT_EQ(SpatialDecDefaultSpecificConfig(&config_, codec, 48000, 16,
                                              DECODER_LEVEL_0, 0, 1),
              MPS_OK);
    config_.syntaxFlags = syntaxFlags;
    config_.freqRes = freqRes;
    config_.bitstreamOttBands[0] = static_cast<UCHAR>(freqRes);
    config_.numOttBandsIPD = 2;
    decoder_->pConfigCurrent = &config_;
  }

  spatialDec* decoder_ = nullptr;
  SPATIAL_SPECIFIC_CONFIG config_{};
  SPATIAL_BS_FRAME frame_{};
  BS_LL_STATE llState_{};
};

TEST(SpatialDecDefaultSpecificConfigTest, SelectsExpectedDefaultsForLowDelayCodecs) {
  SPATIAL_SPECIFIC_CONFIG config = {};

  ASSERT_EQ(SpatialDecDefaultSpecificConfig(&config, AOT_ER_AAC_ELD, 48000, 16,
                                            DECODER_LEVEL_0, 0, 1),
            MPS_OK);
  EXPECT_EQ(config.freqRes, SPATIALDEC_FREQ_RES_23);
  EXPECT_EQ(config.bsFixedGainDMX, SPATIALDEC_GAIN_RSVD2);
  EXPECT_EQ(config.treeConfig, SPATIALDEC_MODE_RSVD7);
  EXPECT_EQ(config.nOttBoxes, 1);
  EXPECT_EQ(config.nInputChannels, 1);
  EXPECT_EQ(config.nOutputChannels, 2);
  EXPECT_EQ(config.OttConfig[0].nOttBands, 0);
}

TEST(SpatialDecDefaultSpecificConfigTest, SelectsExpectedDefaultsForRegularCodecs) {
  SPATIAL_SPECIFIC_CONFIG config = {};

  ASSERT_EQ(SpatialDecDefaultSpecificConfig(&config, AOT_AAC_LC, 44100, 16,
                                            DECODER_LEVEL_0, 0, 1),
            MPS_OK);

  EXPECT_EQ(config.freqRes, SPATIALDEC_FREQ_RES_28);
  EXPECT_EQ(config.bsFixedGainDMX, SPATIALDEC_GAIN_MODE0);
  EXPECT_EQ(config.tempShapeConfig, SPATIALDEC_TS_TPNOWHITE);
  EXPECT_EQ(config.decorrConfig, SPATIALDEC_DECORR_MODE0);
}

TEST(SpatialDecBsFrameLifecycleTest,
     CreatesLosslessBuffersAndLinksPersistentStates) {
  SPATIAL_BS_FRAME frame = {};
  BS_LL_STATE llState = {};

  ASSERT_EQ(SpatialDecCreateBsFrame(&frame, &llState), MPS_OK);
  ASSERT_NE(frame.cmpOttIPDidx, nullptr);
  ASSERT_NE(frame.cmpArbdmxGainIdx, nullptr);
  ASSERT_NE(frame.CLDLosslessData, nullptr);
  ASSERT_NE(frame.ICCLosslessData, nullptr);
  ASSERT_NE(frame.IPDLosslessData, nullptr);
  EXPECT_EQ(frame.newBsData, 0);
  EXPECT_EQ(frame.numParameterSets, 1);
  EXPECT_EQ(frame.CLDLosslessData[0].state, &llState.CLDLosslessState[0]);
  EXPECT_EQ(frame.ICCLosslessData[0].state, &llState.ICCLosslessState[0]);
  EXPECT_EQ(frame.IPDLosslessData[0].state, &llState.IPDLosslessState[0]);

  SpatialDecCloseBsFrame(&frame);
  EXPECT_EQ(frame.cmpOttIPDidx, nullptr);
  EXPECT_EQ(frame.cmpArbdmxGainIdx, nullptr);
  EXPECT_EQ(frame.CLDLosslessData, nullptr);
  EXPECT_EQ(frame.ICCLosslessData, nullptr);
  EXPECT_EQ(frame.IPDLosslessData, nullptr);

  SpatialDecCloseBsFrame(nullptr);
}

TEST_F(SacBitdecFixture,
       DecodeHeaderConfiguresHybridMappingAndResidualStateForUsac) {
  PrepareConfig(AOT_AAC_LC, SACDEC_SYNTAX_USAC, SPATIALDEC_FREQ_RES_28);
  config_.bResidualCoding = 1;
  config_.ResidualConfig[0].bResidualPresent = 1;
  config_.ResidualConfig[0].nResidualBands = 5;
  config_.bsPhaseCoding = 1;
  decoder_->upmixType = UPMIXTYPE_BYPASS;

  ASSERT_EQ(SpatialDecDecodeHeader(decoder_, &config_), MPS_OK);

  EXPECT_EQ(decoder_->samplingFreq, 48000);
  EXPECT_EQ(decoder_->timeSlots, 16);
  EXPECT_EQ(decoder_->frameLength, 16 * decoder_->qmfBands);
  EXPECT_EQ(decoder_->hybridBands, SacGetHybridSubbands(decoder_->qmfBands));
  EXPECT_EQ(decoder_->bitstreamParameterBands, SPATIALDEC_FREQ_RES_28);
  EXPECT_EQ(decoder_->numParameterBands, SPATIALDEC_FREQ_RES_28);
  EXPECT_EQ(decoder_->numOttBoxes, 1);
  EXPECT_EQ(decoder_->numInputChannels, 1);
  EXPECT_EQ(decoder_->numOutputChannelsAT, decoder_->numInputChannels);
  EXPECT_EQ(decoder_->phaseCoding, 1);
  EXPECT_EQ(decoder_->residualCoding, 1);
  EXPECT_EQ(decoder_->residualPresent[0], 1);
  EXPECT_EQ(decoder_->residualBands[0], 5);
  EXPECT_GE(decoder_->residualQMFBands[0], 3);
  EXPECT_EQ(decoder_->numDirektSignals, 1);
  EXPECT_EQ(decoder_->numDecorSignals, 1);
  EXPECT_EQ(decoder_->numVChannels, 2);
}

TEST_F(SacBitdecFixture, DecodeHeaderSupportsLowDelayKernelTables) {
  PrepareConfig(AOT_ER_AAC_ELD, SACDEC_SYNTAX_LD, SPATIALDEC_FREQ_RES_23);

  ASSERT_EQ(SpatialDecDecodeHeader(decoder_, &config_), MPS_OK);

  EXPECT_EQ(decoder_->hybridBands, decoder_->qmfBands);
  EXPECT_EQ(decoder_->bitstreamParameterBands, SPATIALDEC_FREQ_RES_23);
  EXPECT_EQ(decoder_->param2hyb[0], 0);
  EXPECT_GT(decoder_->param2hyb[decoder_->numParameterBands], 0);
  EXPECT_GT(decoder_->kernels_width[0], 0);
}

TEST_F(SacBitdecFixture, DecodeHeaderRejectsUnsupportedParameterBandCounts) {
  PrepareConfig(AOT_AAC_LC, 0, static_cast<SPATIALDEC_FREQ_RES>(6));

  EXPECT_EQ(SpatialDecDecodeHeader(decoder_, &config_),
            MPS_INVALID_PARAMETERBANDS);
}

TEST_F(SacBitdecFixture,
       DecodeFrameExtendsFramesAndCopiesMappedSmoothingState) {
  PrepareConfig(AOT_AAC_LC, 0, SPATIALDEC_FREQ_RES_28);
  ASSERT_EQ(SpatialDecDecodeHeader(decoder_, &config_), MPS_OK);
  ASSERT_EQ(SpatialDecCreateBsFrame(&frame_, &llState_), MPS_OK);

  frame_.numParameterSets = 1;
  frame_.paramSlot[0] = decoder_->timeSlots - 2;
  frame_.bsSmoothMode[0] = 3;
  frame_.bsSmoothTime[0] = 1;
  frame_.bsFreqResStrideSmg[0] = 0;
  frame_.bsSmgData[0][0] = 1;
  frame_.CLDLosslessData[0].bsXXXDataMode[0] = 0;
  frame_.ICCLosslessData[0].bsXXXDataMode[0] = 0;

  ASSERT_EQ(SpatialDecDecodeFrame(decoder_, &frame_), MPS_OK);

  EXPECT_EQ(decoder_->extendFrame, 1);
  EXPECT_EQ(frame_.numParameterSets, 2);
  EXPECT_EQ(frame_.paramSlot[1], decoder_->timeSlots - 1);
  EXPECT_GT(decoder_->smgTime[0], 0);
  EXPECT_EQ(decoder_->smgData[0][0], 1);
  EXPECT_EQ(decoder_->smgTime[1], decoder_->smgTime[0]);
  EXPECT_EQ(decoder_->smgData[1][0], decoder_->smgData[0][0]);
}

TEST_F(SacBitdecFixture, DecodeFrameReusesPreviousSmoothingStateInCopyMode) {
  PrepareConfig(AOT_AAC_LC, 0, SPATIALDEC_FREQ_RES_28);
  ASSERT_EQ(SpatialDecDecodeHeader(decoder_, &config_), MPS_OK);
  ASSERT_EQ(SpatialDecCreateBsFrame(&frame_, &llState_), MPS_OK);

  decoder_->smoothState->prevSmgTime = 512;
  decoder_->smoothState->prevSmgData[0] = 1;
  frame_.numParameterSets = 1;
  frame_.paramSlot[0] = decoder_->timeSlots - 1;
  frame_.bsSmoothMode[0] = 1;
  frame_.CLDLosslessData[0].bsXXXDataMode[0] = 0;
  frame_.ICCLosslessData[0].bsXXXDataMode[0] = 0;

  ASSERT_EQ(SpatialDecDecodeFrame(decoder_, &frame_), MPS_OK);

  EXPECT_EQ(decoder_->extendFrame, 0);
  EXPECT_EQ(decoder_->smgTime[0], 512);
  EXPECT_EQ(decoder_->smgData[0][0], 1);
}

}  // namespace
