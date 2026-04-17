#include <gtest/gtest.h>

#include "sacenc_bitstream.h"

namespace {

FDK_BITSTREAM MakeReader(UCHAR* buffer, UINT bufferSize, UINT validBits) {
  FDK_BITSTREAM bitstream = {};
  FDKinitBitStream(&bitstream, buffer, bufferSize, validBits, BS_READER);
  return bitstream;
}

SPATIALSPECIFICCONFIG MakeSpatialSpecificConfig(INT samplingFrequency) {
  SPATIALSPECIFICCONFIG config = {};
  config.bsSamplingFrequency = samplingFrequency;
  config.bsFrameLength = 15;
  config.numBands = 23;
  config.bsTreeConfig = TREE_212;
  config.bsQuantMode = QUANTMODE_FINE;
  config.bsFixedGainDMX = FIXEDGAINDMX_2;
  config.bsDecorrConfig = DECORR_QMFSPLIT1;
  config.treeDescription.numOttBoxes = 1;
  config.ottConfig[0].bsOttBands = 5;
  return config;
}

class SacencBitstreamTest : public ::testing::Test {
 protected:
  HANDLE_BSF_INSTANCE encoder = nullptr;

  void TearDown() override {
    if (encoder != nullptr) {
      EXPECT_EQ(fdk_sacenc_destroySpatialBitstreamEncoder(&encoder), SACENC_OK);
    }
  }

  void CreateEncoder() {
    ASSERT_EQ(fdk_sacenc_createSpatialBitstreamEncoder(&encoder), SACENC_OK);
    ASSERT_NE(encoder, nullptr);
  }

  void CreateAndInitEncoder() {
    CreateEncoder();
    ASSERT_EQ(fdk_sacenc_initSpatialBitstreamEncoder(encoder), SACENC_OK);
  }
};

TEST_F(SacencBitstreamTest,
       CreateAndDestroySpatialBitstreamEncoderValidateHandlePointers) {
  EXPECT_EQ(fdk_sacenc_createSpatialBitstreamEncoder(nullptr),
            SACENC_INVALID_HANDLE);

  HANDLE_BSF_INSTANCE nullEncoder = nullptr;
  EXPECT_EQ(fdk_sacenc_destroySpatialBitstreamEncoder(nullptr),
            SACENC_INVALID_HANDLE);
  EXPECT_EQ(fdk_sacenc_destroySpatialBitstreamEncoder(&nullEncoder),
            SACENC_INVALID_HANDLE);

  CreateEncoder();

  EXPECT_EQ(fdk_sacenc_destroySpatialBitstreamEncoder(&encoder), SACENC_OK);
  EXPECT_EQ(encoder, nullptr);
}

TEST_F(SacencBitstreamTest,
       InitAndGettersExposeDefaultFrameAndConfigStorage) {
  EXPECT_EQ(fdk_sacenc_initSpatialBitstreamEncoder(nullptr),
            SACENC_INVALID_HANDLE);
  EXPECT_EQ(fdk_sacenc_getSpatialSpecificConfig(nullptr), nullptr);

  CreateAndInitEncoder();

  SPATIALFRAME* frame = fdk_sacenc_getSpatialFrame(encoder, READ_SPATIALFRAME);
  ASSERT_NE(frame, nullptr);
  EXPECT_EQ(frame->bsIndependencyFlag, 1);
  EXPECT_EQ(frame->framingInfo.numParamSets, 1);

  EXPECT_EQ(fdk_sacenc_getSpatialFrame(encoder,
                                       static_cast<SPATIALFRAME_TYPE>(99)),
            nullptr);
  EXPECT_NE(fdk_sacenc_getSpatialSpecificConfig(encoder), nullptr);
}

TEST(SacencBitstreamConfigTest,
     WriteSpatialSpecificConfigRejectsInvalidArgumentsAndBandLayouts) {
  SPATIALSPECIFICCONFIG config = MakeSpatialSpecificConfig(44100);
  UCHAR buffer[16] = {};
  INT outputBits = 0;

  EXPECT_EQ(
      fdk_sacenc_writeSpatialSpecificConfig(nullptr, buffer, sizeof(buffer),
                                            &outputBits),
      SACENC_INVALID_HANDLE);
  EXPECT_EQ(
      fdk_sacenc_writeSpatialSpecificConfig(&config, nullptr, sizeof(buffer),
                                            &outputBits),
      SACENC_INVALID_HANDLE);
  EXPECT_EQ(
      fdk_sacenc_writeSpatialSpecificConfig(&config, buffer, sizeof(buffer),
                                            nullptr),
      SACENC_INVALID_HANDLE);

  config.numBands = 6;
  EXPECT_EQ(
      fdk_sacenc_writeSpatialSpecificConfig(&config, buffer, sizeof(buffer),
                                            &outputBits),
      SACENC_INVALID_CONFIG);
}

TEST(SacencBitstreamConfigTest, WriteSpatialSpecificConfigEncodesMappedFields) {
  SPATIALSPECIFICCONFIG config = MakeSpatialSpecificConfig(44100);
  UCHAR buffer[16] = {};
  INT outputBits = 0;

  ASSERT_EQ(
      fdk_sacenc_writeSpatialSpecificConfig(&config, buffer, sizeof(buffer),
                                            &outputBits),
      SACENC_OK);
  ASSERT_GT(outputBits, 0);

  FDK_BITSTREAM reader = MakeReader(buffer, sizeof(buffer), outputBits);
  EXPECT_EQ(FDKreadBits(&reader, 4), 4u);
  EXPECT_EQ(FDKreadBits(&reader, 5), 15u);
  EXPECT_EQ(FDKreadBits(&reader, 3), 1u);
  EXPECT_EQ(FDKreadBits(&reader, 4), 7u);
  EXPECT_EQ(FDKreadBits(&reader, 2), 0u);
  EXPECT_EQ(FDKreadBits(&reader, 1), 0u);
  EXPECT_EQ(FDKreadBits(&reader, 3), 2u);
  EXPECT_EQ(FDKreadBits(&reader, 2), 0u);
  EXPECT_EQ(FDKreadBits(&reader, 2), 1u);
}

TEST(SacencBitstreamConfigTest,
     WriteSpatialSpecificConfigUsesEscapeIndexForUnknownSamplingRate) {
  SPATIALSPECIFICCONFIG config = MakeSpatialSpecificConfig(12345);
  UCHAR buffer[16] = {};
  INT outputBits = 0;

  ASSERT_EQ(
      fdk_sacenc_writeSpatialSpecificConfig(&config, buffer, sizeof(buffer),
                                            &outputBits),
      SACENC_OK);

  FDK_BITSTREAM reader = MakeReader(buffer, sizeof(buffer), outputBits);
  EXPECT_EQ(FDKreadBits(&reader, 4), 15u);
  EXPECT_EQ(FDKreadBits(&reader, 24), 12345u);
}

TEST(SacencBitstreamFrameTest,
     DuplicateParameterSetRejectsNullHandlesAndCopiesSelectedSet) {
  SPATIALFRAME from = {};
  SPATIALFRAME to = {};

  EXPECT_EQ(fdk_sacenc_duplicateParameterSet(nullptr, 0, &to, 0),
            SACENC_INVALID_HANDLE);
  EXPECT_EQ(fdk_sacenc_duplicateParameterSet(&from, 0, nullptr, 0),
            SACENC_INVALID_HANDLE);

  from.ottData.cld[0][1][0] = 7;
  from.ottData.icc[0][1][0] = -3;
  from.CLDLosslessData.bsXXXDataMode[0][1] = FINECOARSE;
  from.CLDLosslessData.bsDataPair[0][1] = 1;
  from.CLDLosslessData.bsQuantCoarseXXX[0][1] = 1;
  from.CLDLosslessData.bsFreqResStrideXXX[0][1] = 3;
  from.ICCLosslessData.bsXXXDataMode[0][1] = KEEP;
  from.ICCLosslessData.bsDataPair[0][1] = 1;
  from.ICCLosslessData.bsQuantCoarseXXX[0][1] = 1;
  from.ICCLosslessData.bsFreqResStrideXXX[0][1] = 2;

  ASSERT_EQ(fdk_sacenc_duplicateParameterSet(&from, 1, &to, 0), SACENC_OK);
  EXPECT_EQ(to.ottData.cld[0][0][0], 7);
  EXPECT_EQ(to.ottData.icc[0][0][0], -3);
  EXPECT_EQ(to.CLDLosslessData.bsXXXDataMode[0][0], FINECOARSE);
  EXPECT_EQ(to.CLDLosslessData.bsDataPair[0][0], 1);
  EXPECT_EQ(to.CLDLosslessData.bsQuantCoarseXXX[0][0], 1);
  EXPECT_EQ(to.CLDLosslessData.bsFreqResStrideXXX[0][0], 3);
  EXPECT_EQ(to.ICCLosslessData.bsXXXDataMode[0][0], KEEP);
  EXPECT_EQ(to.ICCLosslessData.bsDataPair[0][0], 1);
  EXPECT_EQ(to.ICCLosslessData.bsQuantCoarseXXX[0][0], 1);
  EXPECT_EQ(to.ICCLosslessData.bsFreqResStrideXXX[0][0], 2);
}

TEST_F(SacencBitstreamTest, WriteSpatialFrameRejectsInvalidArguments) {
  UCHAR buffer[64] = {};
  INT outputBits = 0;

  EXPECT_EQ(fdk_sacenc_writeSpatialFrame(nullptr, sizeof(buffer), &outputBits,
                                         nullptr),
            SACENC_INVALID_HANDLE);
  EXPECT_EQ(fdk_sacenc_writeSpatialFrame(buffer, sizeof(buffer), nullptr,
                                         nullptr),
            SACENC_INVALID_HANDLE);
}

TEST_F(SacencBitstreamTest, WriteSpatialFrameEmitsFramingInfoAndClearsFrame) {
  UCHAR buffer[128] = {};
  INT outputBits = 0;

  CreateAndInitEncoder();

  *fdk_sacenc_getSpatialSpecificConfig(encoder) = MakeSpatialSpecificConfig(44100);

  SPATIALFRAME* frame = fdk_sacenc_getSpatialFrame(encoder, READ_SPATIALFRAME);
  ASSERT_NE(frame, nullptr);
  frame->framingInfo.bsFramingType = 1;
  frame->framingInfo.numParamSets = 2;
  frame->framingInfo.bsParamSlots[0] = 4;
  frame->framingInfo.bsParamSlots[1] = 10;
  frame->bsIndependencyFlag = 0;
  frame->ottData.cld[0][0][0] = 1;
  frame->ottData.cld[0][1][0] = 2;
  frame->ottData.icc[0][0][0] = 1;
  frame->ottData.icc[0][1][0] = 2;
  frame->bUseBBCues = 1;

  ASSERT_EQ(
      fdk_sacenc_writeSpatialFrame(buffer, sizeof(buffer), &outputBits, encoder),
      SACENC_OK);
  ASSERT_GT(outputBits, 0);

  FDK_BITSTREAM reader = MakeReader(buffer, sizeof(buffer), outputBits);
  EXPECT_EQ(FDKreadBits(&reader, 1), 1u);
  EXPECT_EQ(FDKreadBits(&reader, 1), 1u);
  EXPECT_EQ(FDKreadBits(&reader, 4), 4u);
  EXPECT_EQ(FDKreadBits(&reader, 4), 10u);
  EXPECT_EQ(FDKreadBits(&reader, 1), 0u);

  frame = fdk_sacenc_getSpatialFrame(encoder, READ_SPATIALFRAME);
  ASSERT_NE(frame, nullptr);
  EXPECT_EQ(frame->bsIndependencyFlag, 1);
  EXPECT_EQ(frame->framingInfo.numParamSets, 1);
}

TEST_F(SacencBitstreamTest,
       WriteSpatialFrameSupportsBroadbandCuePathForSingleParameterSet) {
  UCHAR buffer[128] = {};
  INT outputBits = 0;

  CreateAndInitEncoder();

  *fdk_sacenc_getSpatialSpecificConfig(encoder) = MakeSpatialSpecificConfig(44100);

  SPATIALFRAME* frame = fdk_sacenc_getSpatialFrame(encoder, READ_SPATIALFRAME);
  ASSERT_NE(frame, nullptr);
  frame->bUseBBCues = 1;

  EXPECT_EQ(
      fdk_sacenc_writeSpatialFrame(buffer, sizeof(buffer), &outputBits, encoder),
      SACENC_OK);
  EXPECT_GT(outputBits, 0);
}

}  // namespace
