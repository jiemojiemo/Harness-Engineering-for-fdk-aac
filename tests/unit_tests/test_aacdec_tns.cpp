#include <array>

#include <gtest/gtest.h>

#include "block.h"
#include "channelinfo.h"

namespace {

struct BitStreamBuilder {
  std::array<UCHAR, 32> buffer = {};
  FDK_BITSTREAM writer = {};

  BitStreamBuilder() {
    FDKinitBitStream(&writer, buffer.data(), buffer.size(), 0, BS_WRITER);
  }

  void Write(UINT value, UINT bits) { FDKwriteBits(&writer, value, bits); }

  FDK_BITSTREAM MakeReader() const {
    FDK_BITSTREAM reader;
    FDKinitBitStream(&reader, const_cast<UCHAR *>(buffer.data()), buffer.size(),
                     FDKgetValidBits(const_cast<FDK_BITSTREAM *>(&writer)),
                     BS_READER);
    return reader;
  }
};

CIcsInfo MakeIcsInfo(BLOCK_TYPE windowSequence, UCHAR totalSfBands = 4) {
  CIcsInfo info = {};
  info.WindowSequence = windowSequence;
  info.WindowGroups = (windowSequence == BLOCK_SHORT) ? 8 : 1;
  info.WindowGroupLength[0] = 1;
  info.TotalSfBands = totalSfBands;
  info.MaxSfBands = totalSfBands;
  return info;
}

SamplingRateInfo MakeSamplingRateInfo(UCHAR samplingRateIndex = 4) {
  static const SHORT kLongOffsets[] = {0, 2, 4, 6, 8};
  static const SHORT kShortOffsets[] = {0, 1, 2, 3, 4};

  SamplingRateInfo info = {};
  info.samplingRateIndex = samplingRateIndex;
  info.ScaleFactorBands_Long = kLongOffsets;
  info.ScaleFactorBands_Short = kShortOffsets;
  info.NumberOfScaleFactorBands_Long = 4;
  info.NumberOfScaleFactorBands_Short = 4;
  return info;
}

}  // namespace

TEST(CTnsResetTest, ClearsFilterStateAndFlags) {
  CTnsData tnsData = {};
  tnsData.Filter[0][0].Coeff[0] = 7;
  tnsData.NumberOfFilters[0] = 2;
  tnsData.DataPresent = 1;
  tnsData.Active = 1;
  tnsData.GainLd = 9;

  CTns_Reset(&tnsData);

  EXPECT_EQ(tnsData.Filter[0][0].Coeff[0], 0);
  EXPECT_EQ(tnsData.NumberOfFilters[0], 0);
  EXPECT_EQ(tnsData.DataPresent, 0);
  EXPECT_EQ(tnsData.Active, 0);
  EXPECT_EQ(tnsData.GainLd, 9);
}

TEST(CTnsReadDataPresentFlagTest, ReadsSinglePresenceBit) {
  BitStreamBuilder bits;
  bits.Write(1, 1);
  FDK_BITSTREAM reader = bits.MakeReader();
  CTnsData tnsData = {};

  CTns_ReadDataPresentFlag(&reader, &tnsData);

  EXPECT_EQ(tnsData.DataPresent, 1);
}

TEST(CTnsReadTest, ReturnsImmediatelyWhenDataIsNotPresent) {
  BitStreamBuilder bits;
  FDK_BITSTREAM reader = bits.MakeReader();
  CTnsData tnsData = {};
  tnsData.Active = 0;
  const CIcsInfo icsInfo = MakeIcsInfo(BLOCK_LONG);

  const AAC_DECODER_ERROR result = CTns_Read(&reader, &tnsData, &icsInfo, 0);

  EXPECT_EQ(result, AAC_DEC_OK);
  EXPECT_EQ(tnsData.Active, 0);
  EXPECT_EQ(tnsData.GainLd, 0);
}

TEST(CTnsReadTest, ParsesLongFilterAndSignExtendsCoefficients) {
  BitStreamBuilder bits;
  bits.Write(1, 2);
  bits.Write(1, 1);
  bits.Write(7, 6);
  bits.Write(2, 5);
  bits.Write(1, 1);
  bits.Write(1, 1);
  bits.Write(5, 3);
  bits.Write(3, 3);
  FDK_BITSTREAM reader = bits.MakeReader();
  CTnsData tnsData = {};
  tnsData.DataPresent = 1;
  const CIcsInfo icsInfo = MakeIcsInfo(BLOCK_LONG, 4);

  const AAC_DECODER_ERROR result = CTns_Read(&reader, &tnsData, &icsInfo, 0);

  ASSERT_EQ(result, AAC_DEC_OK);
  ASSERT_EQ(tnsData.NumberOfFilters[0], 1);
  EXPECT_EQ(tnsData.Filter[0][0].StartBand, 0);
  EXPECT_EQ(tnsData.Filter[0][0].StopBand, 4);
  EXPECT_EQ(tnsData.Filter[0][0].Order, 2);
  EXPECT_EQ(tnsData.Filter[0][0].Direction, -1);
  EXPECT_EQ(tnsData.Filter[0][0].Resolution, 4);
  EXPECT_EQ(tnsData.Filter[0][0].Coeff[0], -3);
  EXPECT_EQ(tnsData.Filter[0][0].Coeff[1], 3);
  EXPECT_EQ(tnsData.GainLd, 4);
  EXPECT_EQ(tnsData.Active, 1);
}

TEST(CTnsReadTest, RejectsLegacyFilterOrdersAboveMaximum) {
  BitStreamBuilder bits;
  bits.Write(1, 2);
  bits.Write(0, 1);
  bits.Write(1, 6);
  bits.Write(21, 5);
  FDK_BITSTREAM reader = bits.MakeReader();
  CTnsData tnsData = {};
  tnsData.DataPresent = 1;
  const CIcsInfo icsInfo = MakeIcsInfo(BLOCK_LONG, 4);

  const AAC_DECODER_ERROR result = CTns_Read(&reader, &tnsData, &icsInfo, 0);

  EXPECT_EQ(result, AAC_DEC_TNS_READ_ERROR);
}

TEST(CTnsReadTest, ReadsUsacFilterUsingFourBitOrderField) {
  BitStreamBuilder bits;
  bits.Write(1, 2);
  bits.Write(0, 1);
  bits.Write(1, 6);
  bits.Write(1, 4);
  bits.Write(0, 1);
  bits.Write(0, 1);
  bits.Write(0, 3);
  FDK_BITSTREAM reader = bits.MakeReader();
  CTnsData tnsData = {};
  tnsData.DataPresent = 1;
  const CIcsInfo icsInfo = MakeIcsInfo(BLOCK_LONG, 4);

  const AAC_DECODER_ERROR result =
      CTns_Read(&reader, &tnsData, &icsInfo, AC_USAC);

  ASSERT_EQ(result, AAC_DEC_OK);
  EXPECT_EQ(tnsData.Filter[0][0].Order, 1);
  EXPECT_EQ(tnsData.Filter[0][0].Direction, 1);
  EXPECT_EQ(tnsData.Filter[0][0].Resolution, 3);
  EXPECT_EQ(tnsData.Filter[0][0].Coeff[0], 0);
  EXPECT_EQ(tnsData.GainLd, 4);
}

TEST(CTnsReadDataPresentUsacTest, CopiesSharedTnsDataWhenCommonWindowIsUsed) {
  BitStreamBuilder bits;
  bits.Write(1, 1);
  bits.Write(1, 1);
  bits.Write(1, 2);
  bits.Write(0, 1);
  bits.Write(1, 6);
  bits.Write(0, 4);
  FDK_BITSTREAM reader = bits.MakeReader();
  CTnsData first = {};
  CTnsData second = {};
  UCHAR tnsOnLeftRight = 0;
  const CIcsInfo icsInfo = MakeIcsInfo(BLOCK_LONG, 4);

  CTns_ReadDataPresentUsac(&reader, &first, &second, &tnsOnLeftRight, &icsInfo,
                           AC_USAC, 0, 1);

  EXPECT_EQ(tnsOnLeftRight, 1);
  EXPECT_EQ(first.DataPresent, 0);
  EXPECT_EQ(first.Active, 1);
  EXPECT_EQ(first.NumberOfFilters[0], 1);
  EXPECT_EQ(first.Filter[0][0].Order, 0);
  EXPECT_EQ(second.Active, 1);
  EXPECT_EQ(second.DataPresent, 0);
  EXPECT_EQ(second.NumberOfFilters[0], 1);
}

TEST(CTnsReadDataPresentUsacTest, MarksBothChannelsWhenSharedPresenceBitIsSet) {
  BitStreamBuilder bits;
  bits.Write(0, 1);
  bits.Write(1, 1);
  bits.Write(1, 1);
  FDK_BITSTREAM reader = bits.MakeReader();
  CTnsData first = {};
  CTnsData second = {};
  UCHAR tnsOnLeftRight = 1;
  const CIcsInfo icsInfo = MakeIcsInfo(BLOCK_LONG, 4);

  CTns_ReadDataPresentUsac(&reader, &first, &second, &tnsOnLeftRight, &icsInfo,
                           0, 0, 1);

  EXPECT_EQ(tnsOnLeftRight, 1);
  EXPECT_EQ(first.DataPresent, 1);
  EXPECT_EQ(second.DataPresent, 1);
}

TEST(CTnsReadDataPresentUsacTest, AssignsSingleChannelPresenceWithoutCommonWindow) {
  BitStreamBuilder bits;
  bits.Write(0, 1);
  bits.Write(0, 1);
  bits.Write(1, 1);
  FDK_BITSTREAM reader = bits.MakeReader();
  CTnsData first = {};
  CTnsData second = {};
  UCHAR tnsOnLeftRight = 0;
  const CIcsInfo icsInfo = MakeIcsInfo(BLOCK_LONG, 4);

  CTns_ReadDataPresentUsac(&reader, &first, &second, &tnsOnLeftRight, &icsInfo,
                           0, 0, 0);

  EXPECT_EQ(tnsOnLeftRight, 0);
  EXPECT_EQ(first.DataPresent, 0);
  EXPECT_EQ(second.DataPresent, 1);
}

TEST(CTnsApplyTest, LeavesSpectrumUnchangedWhenTnsIsInactive) {
  CTnsData tnsData = {};
  const CIcsInfo icsInfo = MakeIcsInfo(BLOCK_LONG, 4);
  const SamplingRateInfo samplingRateInfo = MakeSamplingRateInfo();
  std::array<FIXP_DBL, 8> spectrum = {1, 2, 3, 4, 5, 6, 7, 8};
  const auto original = spectrum;

  CTns_Apply(&tnsData, &icsInfo, spectrum.data(), &samplingRateInfo, 1024, 4, 0,
             0);

  EXPECT_EQ(spectrum, original);
}

TEST(CTnsApplyTest, AppliesResolutionThreeFilterForGranuleLength480) {
  CTnsData tnsData = {};
  tnsData.Active = 1;
  tnsData.NumberOfFilters[0] = 1;
  tnsData.Filter[0][0].Order = 1;
  tnsData.Filter[0][0].Resolution = 3;
  tnsData.Filter[0][0].Direction = 1;
  tnsData.Filter[0][0].StartBand = 0;
  tnsData.Filter[0][0].StopBand = 2;
  const CIcsInfo icsInfo = MakeIcsInfo(BLOCK_LONG, 4);
  const SamplingRateInfo samplingRateInfo = MakeSamplingRateInfo(4);
  std::array<FIXP_DBL, 8> spectrum = {0x1000, 0x2000, 0x3000, 0x4000,
                                      0x5000, 0x6000, 0x7000, 0x8000};
  const auto original = spectrum;

  CTns_Apply(&tnsData, &icsInfo, spectrum.data(), &samplingRateInfo, 480, 4, 0,
             0);

  EXPECT_EQ(spectrum, original);
}

TEST(CTnsApplyTest, AppliesResolutionFourFilterForGranuleLength512WithIgf) {
  CTnsData tnsData = {};
  tnsData.Active = 1;
  tnsData.NumberOfFilters[0] = 1;
  tnsData.Filter[0][0].Order = 1;
  tnsData.Filter[0][0].Resolution = 4;
  tnsData.Filter[0][0].Direction = -1;
  tnsData.Filter[0][0].StartBand = 1;
  tnsData.Filter[0][0].StopBand = 4;
  const CIcsInfo icsInfo = MakeIcsInfo(BLOCK_LONG, 4);
  const SamplingRateInfo samplingRateInfo = MakeSamplingRateInfo(4);
  std::array<FIXP_DBL, 8> spectrum = {0x1000, 0x2000, 0x3000, 0x4000,
                                      0x5000, 0x6000, 0x7000, 0x8000};
  const auto original = spectrum;

  CTns_Apply(&tnsData, &icsInfo, spectrum.data(), &samplingRateInfo, 512, 3, 1,
             0);

  EXPECT_EQ(spectrum, original);
}

TEST(CTnsApplyTest, SkipsSynthesisWhenDefaultGranuleProducesEmptyBandRange) {
  CTnsData tnsData = {};
  tnsData.Active = 1;
  tnsData.NumberOfFilters[0] = 1;
  tnsData.Filter[0][0].Order = 1;
  tnsData.Filter[0][0].Resolution = 3;
  tnsData.Filter[0][0].Direction = 1;
  tnsData.Filter[0][0].StartBand = 2;
  tnsData.Filter[0][0].StopBand = 2;
  const CIcsInfo icsInfo = MakeIcsInfo(BLOCK_LONG, 4);
  const SamplingRateInfo samplingRateInfo = MakeSamplingRateInfo(4);
  std::array<FIXP_DBL, 8> spectrum = {9, 8, 7, 6, 5, 4, 3, 2};
  const auto original = spectrum;

  CTns_Apply(&tnsData, &icsInfo, spectrum.data(), &samplingRateInfo, 1024, 4, 0,
             0);

  EXPECT_EQ(spectrum, original);
}

TEST(CTnsApplyTest, HandlesUsacBandLimitAdjustmentAndZeroOrderFilters) {
  CTnsData tnsData = {};
  tnsData.Active = 1;
  tnsData.NumberOfFilters[0] = 2;
  tnsData.Filter[0][0].Order = 1;
  tnsData.Filter[0][0].Resolution = 4;
  tnsData.Filter[0][0].Direction = 1;
  tnsData.Filter[0][0].StartBand = 0;
  tnsData.Filter[0][0].StopBand = 1;
  tnsData.Filter[0][1].Order = 0;
  const CIcsInfo icsInfo = MakeIcsInfo(BLOCK_LONG, 4);
  const SamplingRateInfo samplingRateInfo = MakeSamplingRateInfo(6);
  std::array<FIXP_DBL, 8> spectrum = {3, 1, 4, 1, 5, 9, 2, 6};

  CTns_Apply(&tnsData, &icsInfo, spectrum.data(), &samplingRateInfo, 1024, 4, 0,
             AC_USAC);

  EXPECT_EQ(spectrum, (std::array<FIXP_DBL, 8>{2, 0, 4, 1, 5, 9, 2, 6}));
}
