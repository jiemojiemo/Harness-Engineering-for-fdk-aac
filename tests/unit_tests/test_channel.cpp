#include <algorithm>
#include <array>
#include <initializer_list>
#include <utility>

#include <gtest/gtest.h>

#include "channel.h"

namespace {

constexpr UCHAR kSentinelCodebook = 0xaa;

FDK_BITSTREAM MakeReader(
    std::array<UCHAR, 16> *buffer,
    std::initializer_list<std::pair<UINT, UINT>> bitFields) {
  FDK_BITSTREAM writer;
  FDKinitBitStream(&writer, buffer->data(), buffer->size(), 0, BS_WRITER);
  for (const auto &field : bitFields) {
    FDKwriteBits(&writer, field.first, field.second);
  }

  FDK_BITSTREAM reader;
  FDKinitBitStream(&reader, buffer->data(), buffer->size(),
                   FDKgetValidBits(&writer), BS_READER);
  return reader;
}

SamplingRateInfo MakeSamplingRateInfo() {
  SamplingRateInfo samplingRateInfo = {};
  samplingRateInfo.NumberOfScaleFactorBands_Long = 10;
  samplingRateInfo.NumberOfScaleFactorBands_Short = 8;
  return samplingRateInfo;
}

struct ChannelReadHarness {
  CAacDecoderChannelInfo channelInfo = {};
  CAacDecoderDynamicData dynamicData = {};
  CAacDecoderChannelInfo *channels[1] = {&channelInfo};

  ChannelReadHarness() { channelInfo.pDynData = &dynamicData; }
};

}  // namespace

TEST(CChannelCodebookTableInitTest,
     MarksTransmittedLongBlockBandsAndClearsRemainingLongWindow) {
  CAacDecoderChannelInfo channelInfo = {};
  CAacDecoderDynamicData dynamicData = {};
  channelInfo.pDynData = &dynamicData;
  channelInfo.icsInfo.WindowSequence = BLOCK_LONG;
  channelInfo.icsInfo.MaxSfBands = 3;
  std::fill(std::begin(dynamicData.aCodeBook), std::end(dynamicData.aCodeBook),
            kSentinelCodebook);

  CChannel_CodebookTableInit(&channelInfo);

  EXPECT_TRUE(std::all_of(dynamicData.aCodeBook, dynamicData.aCodeBook + 3,
                          [](UCHAR codebook) {
                            return codebook == ESCBOOK;
                          }));
  EXPECT_TRUE(std::all_of(dynamicData.aCodeBook + 3,
                          dynamicData.aCodeBook + 64, [](UCHAR codebook) {
                            return codebook == ZERO_HCB;
                          }));
  EXPECT_TRUE(std::all_of(dynamicData.aCodeBook + 64,
                          dynamicData.aCodeBook + 128, [](UCHAR codebook) {
                            return codebook == kSentinelCodebook;
                          }));
}

TEST(CChannelCodebookTableInitTest,
     MarksEachShortWindowBandAndClearsUnusedBands) {
  CAacDecoderChannelInfo channelInfo = {};
  CAacDecoderDynamicData dynamicData = {};
  channelInfo.pDynData = &dynamicData;
  channelInfo.icsInfo.WindowSequence = BLOCK_SHORT;
  channelInfo.icsInfo.MaxSfBands = 2;
  std::fill(std::begin(dynamicData.aCodeBook), std::end(dynamicData.aCodeBook),
            kSentinelCodebook);

  CChannel_CodebookTableInit(&channelInfo);

  for (int window = 0; window < 8; ++window) {
    const int offset = window * 16;
    EXPECT_EQ(dynamicData.aCodeBook[offset], ESCBOOK);
    EXPECT_EQ(dynamicData.aCodeBook[offset + 1], ESCBOOK);
    EXPECT_TRUE(std::all_of(dynamicData.aCodeBook + offset + 2,
                            dynamicData.aCodeBook + offset + 16,
                            [](UCHAR codebook) {
                              return codebook == ZERO_HCB;
                            }));
  }
}

TEST(CChannelElementReadTest, RejectsUnsupportedAudioObjectType) {
  std::array<UCHAR, 16> buffer = {};
  FDK_BITSTREAM bitstream = MakeReader(&buffer, {});
  SamplingRateInfo samplingRateInfo = MakeSamplingRateInfo();

  const AAC_DECODER_ERROR result = CChannelElement_Read(
      &bitstream, nullptr, nullptr, AOT_NONE, &samplingRateInfo, 0, 0, 1024, 1,
      -1, nullptr);

  EXPECT_EQ(result, AAC_DEC_UNSUPPORTED_FORMAT);
}

TEST(CChannelElementReadTest, PropagatesUnsupportedPredictionFromIcsInfo) {
  std::array<UCHAR, 16> buffer = {};
  FDK_BITSTREAM bitstream =
      MakeReader(&buffer, {{3, 4}, {0x7f, 8}, {0, 1}, {BLOCK_LONG, 2},
                           {SHAPE_SINE, 1}, {5, 6}, {1, 1}});
  SamplingRateInfo samplingRateInfo = MakeSamplingRateInfo();
  ChannelReadHarness harness;

  const AAC_DECODER_ERROR result = CChannelElement_Read(
      &bitstream, harness.channels, nullptr, AOT_AAC_LC, &samplingRateInfo, 0,
      0, 1024, 1, -1, nullptr);

  EXPECT_EQ(result, AAC_DEC_UNSUPPORTED_PREDICTION);
  EXPECT_EQ(harness.channelInfo.ElementInstanceTag, 3);
  EXPECT_EQ(harness.dynamicData.RawDataInfo.GlobalGain, 0x7f);
  EXPECT_EQ(harness.channelInfo.icsInfo.Valid, 0);
}

TEST(CChannelElementReadTest, RejectsShortWindowForLfeElement) {
  std::array<UCHAR, 16> buffer = {};
  FDK_BITSTREAM bitstream =
      MakeReader(&buffer, {{2, 4}, {0x55, 8}, {0, 1}, {BLOCK_SHORT, 2},
                           {SHAPE_SINE, 1}, {2, 4}, {0, 7}});
  SamplingRateInfo samplingRateInfo = MakeSamplingRateInfo();
  ChannelReadHarness harness;

  const AAC_DECODER_ERROR result = CChannelElement_Read(
      &bitstream, harness.channels, nullptr, AOT_AAC_LC, &samplingRateInfo, 0,
      AC_EL_LFE, 1024, 1, -1, nullptr);

  EXPECT_EQ(result, AAC_DEC_PARSE_ERROR);
  EXPECT_EQ(harness.channelInfo.icsInfo.WindowSequence, BLOCK_SHORT);
}
