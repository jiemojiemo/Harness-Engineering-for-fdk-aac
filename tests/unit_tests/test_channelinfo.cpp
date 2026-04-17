#include <array>
#include <initializer_list>
#include <utility>

#include <gtest/gtest.h>

#include "channelinfo.h"

namespace {

SamplingRateInfo MakeSamplingRateInfo(UCHAR longBands = 10,
                                      UCHAR shortBands = 6) {
  SamplingRateInfo samplingRateInfo = {};
  samplingRateInfo.NumberOfScaleFactorBands_Long = longBands;
  samplingRateInfo.NumberOfScaleFactorBands_Short = shortBands;
  return samplingRateInfo;
}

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

}  // namespace

TEST(ChannelInfoAccessorsTest, ReturnStoredWindowMetadata) {
  CIcsInfo info = {};
  info.Valid = 1;
  info.WindowShape = SHAPE_KBD;
  info.WindowSequence = BLOCK_START;
  info.WindowGroups = 2;
  info.WindowGroupLength[0] = 3;
  info.MaxSfBands = 9;
  info.TotalSfBands = 12;

  EXPECT_EQ(IsValid(&info), 1);
  EXPECT_EQ(GetWindowShape(&info), SHAPE_KBD);
  EXPECT_EQ(GetWindowSequence(&info), BLOCK_START);
  EXPECT_EQ(GetWindowGroups(&info), 2);
  EXPECT_EQ(GetWindowGroupLength(&info, 0), 3);
  EXPECT_EQ(GetWindowGroupLengthTable(&info), info.WindowGroupLength);
  EXPECT_EQ(GetScaleFactorBandsTransmitted(&info), 9);
  EXPECT_EQ(GetScaleFactorBandsTotal(&info), 12);
}

TEST(ChannelInfoAccessorsTest, ReturnMaximumTransmittedScaleFactorBands) {
  CIcsInfo first = {};
  CIcsInfo second = {};
  first.MaxSfBands = 7;
  second.MaxSfBands = 11;

  EXPECT_EQ(GetScaleMaxFactorBandsTransmitted(&first, &second), 11);
}

TEST(ChannelInfoAccessorsTest, SelectLongBlockScaleFactorBandMetadata) {
  const SHORT longOffsets[] = {0, 4, 8};
  const SHORT shortOffsets[] = {0, 2, 4};
  SamplingRateInfo samplingRateInfo = {};
  samplingRateInfo.ScaleFactorBands_Long = longOffsets;
  samplingRateInfo.ScaleFactorBands_Short = shortOffsets;
  samplingRateInfo.NumberOfScaleFactorBands_Long = 2;
  samplingRateInfo.NumberOfScaleFactorBands_Short = 3;
  CIcsInfo info = {};
  info.WindowSequence = BLOCK_LONG;

  EXPECT_TRUE(IsLongBlock(&info));
  EXPECT_EQ(GetScaleFactorBandOffsets(&info, &samplingRateInfo), longOffsets);
  EXPECT_EQ(GetNumberOfScaleFactorBands(&info, &samplingRateInfo), 2);
  EXPECT_EQ(GetWindowsPerFrame(&info), 1);
  EXPECT_EQ(GetMaximumTnsBands(&info, 3), tns_max_bands_tbl[3][0]);
}

TEST(ChannelInfoAccessorsTest, SelectShortBlockScaleFactorBandMetadata) {
  const SHORT longOffsets[] = {0, 4, 8};
  const SHORT shortOffsets[] = {0, 2, 4};
  SamplingRateInfo samplingRateInfo = {};
  samplingRateInfo.ScaleFactorBands_Long = longOffsets;
  samplingRateInfo.ScaleFactorBands_Short = shortOffsets;
  samplingRateInfo.NumberOfScaleFactorBands_Long = 2;
  samplingRateInfo.NumberOfScaleFactorBands_Short = 3;
  CIcsInfo info = {};
  info.WindowSequence = BLOCK_SHORT;

  EXPECT_FALSE(IsLongBlock(&info));
  EXPECT_EQ(GetScaleFactorBandOffsets(&info, &samplingRateInfo), shortOffsets);
  EXPECT_EQ(GetNumberOfScaleFactorBands(&info, &samplingRateInfo), 3);
  EXPECT_EQ(GetWindowsPerFrame(&info), 8);
  EXPECT_EQ(GetMaximumTnsBands(&info, 3), tns_max_bands_tbl[3][1]);
}

TEST(IcsReadMaxSfbTest, ReadsLongBlockScaleFactorBandCount) {
  std::array<UCHAR, 16> buffer = {};
  FDK_BITSTREAM bitstream = MakeReader(&buffer, {{7, 6}});
  SamplingRateInfo samplingRateInfo = MakeSamplingRateInfo();
  CIcsInfo info = {};
  info.WindowSequence = BLOCK_LONG;

  const AAC_DECODER_ERROR result =
      IcsReadMaxSfb(&bitstream, &info, &samplingRateInfo);

  EXPECT_EQ(result, AAC_DEC_OK);
  EXPECT_EQ(info.MaxSfBands, 7);
  EXPECT_EQ(info.TotalSfBands, 10);
}

TEST(IcsReadMaxSfbTest, RejectsShortBlockBandCountAboveTableLimit) {
  std::array<UCHAR, 16> buffer = {};
  FDK_BITSTREAM bitstream = MakeReader(&buffer, {{7, 4}});
  SamplingRateInfo samplingRateInfo = MakeSamplingRateInfo();
  CIcsInfo info = {};
  info.WindowSequence = BLOCK_SHORT;

  const AAC_DECODER_ERROR result =
      IcsReadMaxSfb(&bitstream, &info, &samplingRateInfo);

  EXPECT_EQ(result, AAC_DEC_PARSE_ERROR);
  EXPECT_EQ(info.MaxSfBands, 7);
  EXPECT_EQ(info.TotalSfBands, 6);
}

TEST(IcsReadTest, ReadsLongBlockWithoutPrediction) {
  std::array<UCHAR, 16> buffer = {};
  FDK_BITSTREAM bitstream = MakeReader(
      &buffer, {{0, 1}, {BLOCK_LONG, 2}, {SHAPE_SINE, 1}, {5, 6}, {0, 1}});
  SamplingRateInfo samplingRateInfo = MakeSamplingRateInfo();
  CIcsInfo info = {};

  const AAC_DECODER_ERROR result =
      IcsRead(&bitstream, &info, &samplingRateInfo, 0);

  EXPECT_EQ(result, AAC_DEC_OK);
  EXPECT_EQ(info.Valid, 1);
  EXPECT_EQ(info.WindowSequence, BLOCK_LONG);
  EXPECT_EQ(info.WindowGroups, 1);
  EXPECT_EQ(info.WindowGroupLength[0], 1);
}

TEST(IcsReadTest, RejectsUnsupportedPredictionData) {
  std::array<UCHAR, 16> buffer = {};
  FDK_BITSTREAM bitstream = MakeReader(
      &buffer, {{0, 1}, {BLOCK_LONG, 2}, {SHAPE_SINE, 1}, {5, 6}, {1, 1}});
  SamplingRateInfo samplingRateInfo = MakeSamplingRateInfo();
  CIcsInfo info = {};

  const AAC_DECODER_ERROR result =
      IcsRead(&bitstream, &info, &samplingRateInfo, 0);

  EXPECT_EQ(result, AAC_DEC_UNSUPPORTED_PREDICTION);
  EXPECT_EQ(info.Valid, 0);
}

TEST(IcsReadTest, UsesLowOverlapShapeForLowDelayLongBlock) {
  std::array<UCHAR, 16> buffer = {};
  FDK_BITSTREAM bitstream = MakeReader(
      &buffer, {{0, 1}, {BLOCK_LONG, 2}, {SHAPE_KBD, 1}, {5, 6}, {0, 1}});
  SamplingRateInfo samplingRateInfo = MakeSamplingRateInfo();
  CIcsInfo info = {};

  const AAC_DECODER_ERROR result =
      IcsRead(&bitstream, &info, &samplingRateInfo, AC_LD);

  EXPECT_EQ(result, AAC_DEC_OK);
  EXPECT_EQ(info.Valid, 1);
  EXPECT_EQ(info.WindowShape, 2);
}

TEST(IcsReadTest, RejectsLowDelayShortBlock) {
  std::array<UCHAR, 16> buffer = {};
  FDK_BITSTREAM bitstream =
      MakeReader(&buffer, {{0, 1}, {BLOCK_SHORT, 2}, {SHAPE_SINE, 1}});
  SamplingRateInfo samplingRateInfo = MakeSamplingRateInfo();
  CIcsInfo info = {};

  const AAC_DECODER_ERROR result =
      IcsRead(&bitstream, &info, &samplingRateInfo, AC_LD);

  EXPECT_EQ(result, AAC_DEC_PARSE_ERROR);
  EXPECT_EQ(info.Valid, 0);
  EXPECT_EQ(info.WindowSequence, BLOCK_LONG);
}

TEST(IcsReadTest, ReadsEldLongBlockWithoutWindowBits) {
  std::array<UCHAR, 16> buffer = {};
  FDK_BITSTREAM bitstream = MakeReader(&buffer, {{4, 6}});
  SamplingRateInfo samplingRateInfo = MakeSamplingRateInfo();
  CIcsInfo info = {};

  const AAC_DECODER_ERROR result =
      IcsRead(&bitstream, &info, &samplingRateInfo, AC_ELD);

  EXPECT_EQ(result, AAC_DEC_OK);
  EXPECT_EQ(info.Valid, 1);
  EXPECT_EQ(info.WindowSequence, BLOCK_LONG);
  EXPECT_EQ(info.WindowShape, SHAPE_SINE);
}

TEST(IcsReadTest, ReadsUsacLongBlockWithoutReservedOrPredictionBits) {
  std::array<UCHAR, 16> buffer = {};
  FDK_BITSTREAM bitstream =
      MakeReader(&buffer, {{BLOCK_LONG, 2}, {SHAPE_KBD, 1}, {5, 6}});
  SamplingRateInfo samplingRateInfo = MakeSamplingRateInfo();
  CIcsInfo info = {};

  const AAC_DECODER_ERROR result =
      IcsRead(&bitstream, &info, &samplingRateInfo, AC_USAC);

  EXPECT_EQ(result, AAC_DEC_OK);
  EXPECT_EQ(info.Valid, 1);
  EXPECT_EQ(info.WindowShape, SHAPE_KBD);
}

TEST(IcsReadTest, GroupsShortWindowsFromScaleFactorGroupingMask) {
  std::array<UCHAR, 16> buffer = {};
  FDK_BITSTREAM bitstream = MakeReader(
      &buffer, {{0, 1}, {BLOCK_SHORT, 2}, {SHAPE_SINE, 1}, {5, 4}, {0x64, 7}});
  SamplingRateInfo samplingRateInfo = MakeSamplingRateInfo();
  CIcsInfo info = {};

  const AAC_DECODER_ERROR result =
      IcsRead(&bitstream, &info, &samplingRateInfo, 0);

  EXPECT_EQ(result, AAC_DEC_OK);
  EXPECT_EQ(info.Valid, 1);
  EXPECT_EQ(info.WindowGroups, 5);
  EXPECT_EQ(info.WindowGroupLength[0], 3);
  EXPECT_EQ(info.WindowGroupLength[2], 2);
  EXPECT_EQ(info.WindowGroupLength[7], 1);
}

TEST(IcsReadTest, PropagatesInvalidScaleFactorBandCount) {
  std::array<UCHAR, 16> buffer = {};
  FDK_BITSTREAM bitstream = MakeReader(
      &buffer, {{0, 1}, {BLOCK_SHORT, 2}, {SHAPE_SINE, 1}, {7, 4}, {0, 7}});
  SamplingRateInfo samplingRateInfo = MakeSamplingRateInfo();
  CIcsInfo info = {};

  const AAC_DECODER_ERROR result =
      IcsRead(&bitstream, &info, &samplingRateInfo, 0);

  EXPECT_EQ(result, AAC_DEC_PARSE_ERROR);
  EXPECT_EQ(info.Valid, 0);
}

TEST(GetSamplingRateInfoTest, SelectsTablesForSupportedFrameLengths) {
  struct {
    UINT frameLength;
    UINT expectedIndex;
  } cases[] = {{1024, 4}, {960, 4}, {768, 2}, {512, 4}, {480, 4}};

  for (const auto &testCase : cases) {
    SamplingRateInfo info = {};

    const AAC_DECODER_ERROR result =
        getSamplingRateInfo(&info, testCase.frameLength, 4, 44100);

    EXPECT_EQ(result, AAC_DEC_OK);
    EXPECT_EQ(info.samplingRateIndex, testCase.expectedIndex);
    EXPECT_EQ(info.samplingRate, 44100U);
    EXPECT_NE(info.ScaleFactorBands_Long, nullptr);
    EXPECT_GT(info.NumberOfScaleFactorBands_Long, 0);
  }
}

TEST(GetSamplingRateInfoTest, SearchesClosestTableForExplicitSampleRate) {
  SamplingRateInfo info = {};

  const AAC_DECODER_ERROR result = getSamplingRateInfo(&info, 1024, 15, 44100);

  EXPECT_EQ(result, AAC_DEC_OK);
  EXPECT_EQ(info.samplingRateIndex, 4U);
  EXPECT_EQ(info.samplingRate, 44100U);
}

TEST(GetSamplingRateInfoTest, SearchesUpscaledRateForSevenHundredSixtyEight) {
  SamplingRateInfo info = {};

  const AAC_DECODER_ERROR result = getSamplingRateInfo(&info, 768, 4, 48000);

  EXPECT_EQ(result, AAC_DEC_OK);
  EXPECT_EQ(info.samplingRateIndex, 2U);
  EXPECT_EQ(info.samplingRate, 48000U);
}

TEST(GetSamplingRateInfoTest, RejectsUnsupportedFrameLength) {
  SamplingRateInfo info = {};

  const AAC_DECODER_ERROR result = getSamplingRateInfo(&info, 2048, 4, 44100);

  EXPECT_EQ(result, AAC_DEC_UNSUPPORTED_FORMAT);
}

TEST(GetSamplingRateInfoTest, RejectsEmptyScaleFactorBandTable) {
  SamplingRateInfo info = {};

  const AAC_DECODER_ERROR result = getSamplingRateInfo(&info, 1024, 14, 44100);

  EXPECT_EQ(result, AAC_DEC_UNSUPPORTED_FORMAT);
  EXPECT_EQ(info.samplingRate, 0U);
}
