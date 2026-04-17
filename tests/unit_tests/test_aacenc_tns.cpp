#include <array>

#include <gtest/gtest.h>

#include "aacenc_tns.h"
#include "psy_configuration.h"
#include "tns_func.h"

namespace {

PSY_CONFIGURATION MakePsyConfiguration(INT sfbCount, INT activeCount) {
  PSY_CONFIGURATION config = {};
  config.sfbCnt = sfbCount;
  config.sfbActive = activeCount;
  for (INT i = 0; i <= sfbCount; ++i) {
    config.sfbOffset[i] = i * 4;
  }
  return config;
}

TEST(FreqToBandWidthRoundingTest, ReturnsLastBandWhenFrequencyExceedsNyquist) {
  const std::array<INT, 5> offsets = {0, 4, 8, 12, 16};

  const INT band =
      FDKaacEnc_FreqToBandWidthRounding(25000, 48000, 4, offsets.data());

  EXPECT_EQ(band, 4);
}

TEST(FreqToBandWidthRoundingTest, RoundsToNearestBandBorder) {
  const std::array<INT, 5> offsets = {0, 4, 8, 12, 16};

  const INT band =
      FDKaacEnc_FreqToBandWidthRounding(9000, 48000, 4, offsets.data());

  EXPECT_EQ(band, 1);
}

TEST(InitTnsConfigurationTest, RejectsNonPositiveChannelCount) {
  TNS_CONFIG config = {};
  PSY_CONFIGURATION psyConfig = MakePsyConfiguration(10, 10);

  const AAC_ENCODER_ERROR result = FDKaacEnc_InitTnsConfiguration(
      64000, 48000, 0, LONG_WINDOW, 1024, 0, 0, &config, &psyConfig, 1, 0);

  EXPECT_EQ(result, static_cast<AAC_ENCODER_ERROR>(1));
}

TEST(InitTnsConfigurationTest, RejectsUnsupportedGranuleLength) {
  TNS_CONFIG config = {};
  PSY_CONFIGURATION psyConfig = MakePsyConfiguration(10, 10);

  const AAC_ENCODER_ERROR result = FDKaacEnc_InitTnsConfiguration(
      64000, 48000, 2, LONG_WINDOW, 777, 0, 0, &config, &psyConfig, 1, 0);

  EXPECT_EQ(result, static_cast<AAC_ENCODER_ERROR>(1));
}

TEST(InitTnsConfigurationTest, ConfiguresLongWindowBandsAndOrders) {
  TNS_CONFIG config = {};
  PSY_CONFIGURATION psyConfig = MakePsyConfiguration(64, 40);

  const AAC_ENCODER_ERROR result = FDKaacEnc_InitTnsConfiguration(
      64000, 48000, 2, LONG_WINDOW, 1024, 0, 0, &config, &psyConfig, 1, 0);

  ASSERT_EQ(result, AAC_ENC_OK);
  EXPECT_EQ(config.tnsActive, TRUE);
  EXPECT_EQ(config.maxOrder, 12);
  EXPECT_EQ(config.coefRes, 4);
  EXPECT_EQ(config.lpcStopBand, 40);
  EXPECT_EQ(config.lpcStopLine, psyConfig.sfbOffset[40]);
  EXPECT_EQ(config.lpcStartBand[LOFILT], 8);
  EXPECT_EQ(config.lpcStartLine[LOFILT], psyConfig.sfbOffset[8]);
  EXPECT_EQ(config.confTab.tnsLimitOrder[HIFILT], 12);
  EXPECT_EQ(config.confTab.tnsLimitOrder[LOFILT], 5);
  EXPECT_EQ(config.confTab.filterEnabled[HIFILT], 1);
  EXPECT_EQ(config.confTab.filterEnabled[LOFILT], 1);
}

TEST(InitTnsConfigurationTest, LowBitrateShortWindowReducesMaxOrder) {
  TNS_CONFIG config = {};
  PSY_CONFIGURATION psyConfig = MakePsyConfiguration(20, 14);

  const AAC_ENCODER_ERROR result = FDKaacEnc_InitTnsConfiguration(
      12000, 44100, 1, SHORT_WINDOW, 1024, 0, 0, &config, &psyConfig, 1, 0);

  ASSERT_EQ(result, AAC_ENC_OK);
  EXPECT_EQ(config.maxOrder, 3);
  EXPECT_EQ(config.coefRes, 3);
  EXPECT_EQ(config.lpcStartBand[LOFILT], 0);
}

TEST(InitTnsConfigurationTest, DisablesTnsWhenNoTabulatedConfigExistsFor480) {
  TNS_CONFIG config = {};
  PSY_CONFIGURATION psyConfig = MakePsyConfiguration(40, 31);

  const AAC_ENCODER_ERROR result = FDKaacEnc_InitTnsConfiguration(
      400000, 48000, 2, LONG_WINDOW, 480, 0, 0, &config, &psyConfig, 1, 0);

  ASSERT_EQ(result, AAC_ENC_OK);
  EXPECT_EQ(config.tnsActive, FALSE);
}

TEST(InitTnsConfigurationTest, UsesTabulatedConfigFor480GranuleLength) {
  TNS_CONFIG config = {};
  PSY_CONFIGURATION psyConfig = MakePsyConfiguration(40, 31);

  const AAC_ENCODER_ERROR result = FDKaacEnc_InitTnsConfiguration(
      30000, 48000, 1, LONG_WINDOW, 480, 1, 0, &config, &psyConfig, 1, 1);

  ASSERT_EQ(result, AAC_ENC_OK);
  EXPECT_EQ(config.tnsActive, TRUE);
  EXPECT_EQ(config.lpcStopBand, 31);
  EXPECT_EQ(config.lpcStartBand[HIFILT], 2);
  EXPECT_EQ(config.lpcStartBand[LOFILT], 1);
  EXPECT_EQ(config.confTab.filterEnabled[HIFILT], 1);
  EXPECT_EQ(config.confTab.seperateFiltersAllowed, 1);
}

TEST(TnsSyncTest, LeavesDestinationUntouchedWhenBlockTypesDiffer) {
  TNS_DATA destData = {};
  TNS_DATA srcData = {};
  TNS_INFO destInfo = {};
  TNS_INFO srcInfo = {};
  TNS_CONFIG config = {};

  destData.dataRaw.Long.subBlockInfo.tnsActive[HIFILT] = 1;
  destInfo.numOfFilters[0] = 2;
  destInfo.coef[0][HIFILT][0] = 7;
  config.maxOrder = 1;

  FDKaacEnc_TnsSync(&destData, &srcData, &destInfo, &srcInfo, LONG_WINDOW,
                    SHORT_WINDOW, &config);

  EXPECT_EQ(destData.dataRaw.Long.subBlockInfo.tnsActive[HIFILT], 1);
  EXPECT_EQ(destInfo.numOfFilters[0], 2);
  EXPECT_EQ(destInfo.coef[0][HIFILT][0], 7);
}

TEST(TnsSyncTest, CopiesSourceFilterWhenCoefficientDifferenceIsSmall) {
  TNS_DATA destData = {};
  TNS_DATA srcData = {};
  TNS_INFO destInfo = {};
  TNS_INFO srcInfo = {};
  TNS_CONFIG config = {};

  srcData.filtersMerged = 1;
  srcData.dataRaw.Long.subBlockInfo.tnsActive[HIFILT] = 1;
  destData.dataRaw.Long.subBlockInfo.tnsActive[HIFILT] = 0;
  destInfo.numOfFilters[0] = 2;
  destInfo.coef[0][HIFILT][0] = 1;
  srcInfo.numOfFilters[0] = 1;
  srcInfo.order[0][HIFILT] = 3;
  srcInfo.length[0][HIFILT] = 5;
  srcInfo.direction[0][HIFILT] = 1;
  srcInfo.coefCompress[0][HIFILT] = 1;
  srcInfo.coef[0][HIFILT][0] = 1;
  srcInfo.coef[0][HIFILT][1] = 1;
  config.maxOrder = 2;

  FDKaacEnc_TnsSync(&destData, &srcData, &destInfo, &srcInfo, LONG_WINDOW,
                    LONG_WINDOW, &config);

  EXPECT_EQ(destData.dataRaw.Long.subBlockInfo.tnsActive[HIFILT], 1);
  EXPECT_EQ(destData.filtersMerged, 1);
  EXPECT_EQ(destInfo.numOfFilters[0], 1);
  EXPECT_EQ(destInfo.order[0][HIFILT], 3);
  EXPECT_EQ(destInfo.length[0][HIFILT], 5);
  EXPECT_EQ(destInfo.direction[0][HIFILT], 1);
  EXPECT_EQ(destInfo.coefCompress[0][HIFILT], 1);
  EXPECT_EQ(destInfo.coef[0][HIFILT][1], 1);
}

TEST(TnsSyncTest, ClearsDestinationWhenSourceHasNoActiveFilter) {
  TNS_DATA destData = {};
  TNS_DATA srcData = {};
  TNS_INFO destInfo = {};
  TNS_INFO srcInfo = {};
  TNS_CONFIG config = {};

  destData.dataRaw.Long.subBlockInfo.tnsActive[HIFILT] = 1;
  destInfo.numOfFilters[0] = 1;
  config.maxOrder = 1;

  FDKaacEnc_TnsSync(&destData, &srcData, &destInfo, &srcInfo, LONG_WINDOW,
                    LONG_WINDOW, &config);

  EXPECT_EQ(destData.dataRaw.Long.subBlockInfo.tnsActive[HIFILT], 0);
  EXPECT_EQ(destInfo.numOfFilters[0], 0);
}

TEST(TnsEncodeTest, ReturnsErrorWhenHighFilterIsInactive) {
  TNS_INFO info = {};
  TNS_DATA data = {};
  TNS_CONFIG config = {};
  std::array<FIXP_DBL, 16> spectrum = {};

  const INT result = FDKaacEnc_TnsEncode(&info, &data, 0, &config, 0,
                                         spectrum.data(), 0, LONG_WINDOW);

  EXPECT_EQ(result, 1);
}

TEST(TnsEncodeTest, EncodesActiveLongFilterAndUsesMergedStartLine) {
  TNS_INFO info = {};
  TNS_DATA data = {};
  TNS_CONFIG config = {};
  std::array<FIXP_DBL, 32> spectrum = {};

  for (size_t i = 0; i < spectrum.size(); ++i) {
    spectrum[i] = static_cast<FIXP_DBL>((i + 1) << 20);
  }

  data.filtersMerged = 1;
  data.dataRaw.Long.subBlockInfo.tnsActive[HIFILT] = 1;
  info.numOfFilters[0] = 1;
  info.order[0][0] = 1;
  info.coef[0][0][0] = 0;
  config.coefRes = 4;
  config.lpcStartLine[HIFILT] = 8;
  config.lpcStartLine[LOFILT] = 4;
  config.lpcStopLine = 12;

  const INT result = FDKaacEnc_TnsEncode(&info, &data, 0, &config, 0,
                                         spectrum.data(), 0, LONG_WINDOW);

  EXPECT_EQ(result, 0);
}

}  // namespace
