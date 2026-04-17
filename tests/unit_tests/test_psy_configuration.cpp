#include <gtest/gtest.h>

#include "aacEnc_rom.h"
#include "psy_configuration.h"

AAC_ENCODER_ERROR FDKaacEnc_initSfbTable(const LONG sampleRate,
                                         const INT blockType,
                                         const INT granuleLength,
                                         INT *const sfbOffset,
                                         INT *const sfbCnt);

namespace {

void ExpectOffsetsMatchWidths(const INT *offsets, int count, const UCHAR *widths,
                              int expectedLastOffset) {
  EXPECT_EQ(offsets[0], 0);
  for (int i = 0; i < count; ++i) {
    EXPECT_EQ(offsets[i + 1] - offsets[i], widths[i]);
  }
  EXPECT_EQ(offsets[count], expectedLastOffset);
}

}  // namespace

TEST(FDKaacEncInitSfbTableTest, RejectsUnsupportedFrameLength) {
  INT offsets[MAX_SFB + 1] = {};
  INT count = 0;

  EXPECT_EQ(FDKaacEnc_initSfbTable(44100, LONG_WINDOW, 123, offsets, &count),
            AAC_ENC_INVALID_FRAME_LENGTH);
}

TEST(FDKaacEncInitSfbTableTest, RejectsUnsupportedSampleRate) {
  INT offsets[MAX_SFB + 1] = {};
  INT count = 0;

  EXPECT_EQ(FDKaacEnc_initSfbTable(12345, LONG_WINDOW, 1024, offsets, &count),
            AAC_ENC_UNSUPPORTED_SAMPLINGRATE);
}

TEST(FDKaacEncInitSfbTableTest, UsesLongWindowTableFor44100At1024) {
  INT offsets[MAX_SFB + 1] = {};
  INT count = 0;

  EXPECT_EQ(FDKaacEnc_initSfbTable(44100, LONG_WINDOW, 1024, offsets, &count),
            AAC_ENC_OK);
  EXPECT_EQ(count, p_FDKaacEnc_44100_long_1024.sfbCnt);
  ExpectOffsetsMatchWidths(offsets, count, p_FDKaacEnc_44100_long_1024.sfbWidth,
                           1024);
}

TEST(FDKaacEncInitSfbTableTest, UsesShortWindowTableFor44100At1024) {
  INT offsets[MAX_SFB + 1] = {};
  INT count = 0;

  EXPECT_EQ(FDKaacEnc_initSfbTable(44100, SHORT_WINDOW, 1024, offsets, &count),
            AAC_ENC_OK);
  EXPECT_EQ(count, p_FDKaacEnc_44100_short_128.sfbCnt);
  ExpectOffsetsMatchWidths(offsets, count,
                           p_FDKaacEnc_44100_short_128.sfbWidth, 128);
}

TEST(FDKaacEncInitSfbTableTest, SupportsStartStopAnd960GranuleLengths) {
  INT offsets960[MAX_SFB + 1] = {};
  INT count960 = 0;
  INT offsetsStart[MAX_SFB + 1] = {};
  INT countStart = 0;
  INT offsetsStop[MAX_SFB + 1] = {};
  INT countStop = 0;

  EXPECT_EQ(FDKaacEnc_initSfbTable(44100, LONG_WINDOW, 960, offsets960,
                                   &count960),
            AAC_ENC_OK);
  EXPECT_GT(count960, 0);
  EXPECT_EQ(offsets960[0], 0);
  EXPECT_EQ(offsets960[count960], 960);

  EXPECT_EQ(FDKaacEnc_initSfbTable(44100, START_WINDOW, 1024, offsetsStart,
                                   &countStart),
            AAC_ENC_OK);
  EXPECT_EQ(countStart, p_FDKaacEnc_44100_long_1024.sfbCnt);
  EXPECT_EQ(offsetsStart[countStart], 1024);

  EXPECT_EQ(FDKaacEnc_initSfbTable(44100, STOP_WINDOW, 1024, offsetsStop,
                                   &countStop),
            AAC_ENC_OK);
  EXPECT_EQ(countStop, p_FDKaacEnc_44100_long_1024.sfbCnt);
  EXPECT_EQ(offsetsStop[countStop], 1024);
}

TEST(FDKaacEncInitSfbTableTest, SupportsLdFrameLengths) {
  INT offsets512[MAX_SFB + 1] = {};
  INT count512 = 0;
  INT offsets480[MAX_SFB + 1] = {};
  INT count480 = 0;

  EXPECT_EQ(FDKaacEnc_initSfbTable(32000, LONG_WINDOW, 512, offsets512,
                                   &count512),
            AAC_ENC_OK);
  EXPECT_GT(count512, 0);
  EXPECT_EQ(offsets512[0], 0);
  EXPECT_EQ(offsets512[count512], 512);

  EXPECT_EQ(FDKaacEnc_initSfbTable(32000, LONG_WINDOW, 480, offsets480,
                                   &count480),
            AAC_ENC_OK);
  EXPECT_GT(count480, 0);
  EXPECT_EQ(offsets480[0], 0);
  EXPECT_EQ(offsets480[count480], 480);
}

TEST(FDKaacEncInitPsyConfigurationTest, InitializesLongWindowConfiguration) {
  PSY_CONFIGURATION config;

  ASSERT_EQ(FDKaacEnc_InitPsyConfiguration(64000, 44100, 20000, LONG_WINDOW,
                                           1024, 1, 1, &config, FB_LC),
            AAC_ENC_OK);

  EXPECT_EQ(config.granuleLength, 1024);
  EXPECT_EQ(config.filterbank, FB_LC);
  EXPECT_EQ(config.allowIS, 1);
  EXPECT_EQ(config.allowMS, 1);
  EXPECT_EQ(config.lowpassLine, (2 * 20000 * 1024) / 44100);
  EXPECT_EQ(config.lowpassLineLFE, LFE_LOWPASS_LINE);
  EXPECT_GE(config.sfbActive, 1);
  EXPECT_GE(config.sfbActive, config.sfbActiveLFE);
  EXPECT_GT(config.sfbPcmQuantThreshold[0], static_cast<FIXP_DBL>(0));
  EXPECT_EQ(config.sfbMaskHighFactor[0], static_cast<FIXP_DBL>(0));
  EXPECT_EQ(config.sfbMaskLowFactor[config.sfbCnt - 1],
            static_cast<FIXP_DBL>(0));
}

TEST(FDKaacEncInitPsyConfigurationTest,
     RejectsReducedShortWindowWhenLdTablesLackShortBands) {
  PSY_CONFIGURATION config;

  EXPECT_EQ(FDKaacEnc_InitPsyConfiguration(128000, 16000, 16000, SHORT_WINDOW,
                                           120, 1, 0, &config, FB_LD),
            AAC_ENC_INVALID_SFB_TABLE);
}

TEST(FDKaacEncInitPsyConfigurationTest,
     InitializesStandardShortWindowConfiguration) {
  PSY_CONFIGURATION config;

  ASSERT_EQ(FDKaacEnc_InitPsyConfiguration(128000, 44100, 16000, SHORT_WINDOW,
                                           1024, 1, 0, &config, FB_LC),
            AAC_ENC_OK);

  EXPECT_EQ(config.granuleLength, 1024);
  EXPECT_EQ(config.filterbank, FB_LC);
  EXPECT_EQ(config.allowIS, 0);
  EXPECT_EQ(config.allowMS, 0);
  EXPECT_EQ(config.lowpassLine, (2 * 16000 * (1024 / TRANS_FAC)) / 44100);
  EXPECT_EQ(config.lowpassLineLFE, 0);
  EXPECT_EQ(config.clipEnergy, static_cast<FIXP_DBL>(0x773593ff) >> 6);
  EXPECT_GT(config.sfbCnt, 0);
  EXPECT_GE(config.sfbActive, 1);
  EXPECT_EQ(config.sfbMaskHighFactor[0], static_cast<FIXP_DBL>(0));
  EXPECT_EQ(config.sfbMaskLowFactorSprEn[config.sfbCnt - 1],
            static_cast<FIXP_DBL>(0));
}

TEST(FDKaacEncInitPsyConfigurationTest,
     InitializesReducedFrameLongWindowConfiguration) {
  PSY_CONFIGURATION config;

  ASSERT_EQ(FDKaacEnc_InitPsyConfiguration(128000, 16000, 12000, LONG_WINDOW,
                                           120, 0, 1, &config, FB_LD),
            AAC_ENC_OK);

  EXPECT_EQ(config.granuleLength, 120);
  EXPECT_EQ(config.filterbank, FB_LD);
  EXPECT_EQ(config.allowIS, 0);
  EXPECT_EQ(config.allowMS, 1);
  EXPECT_EQ(config.lowpassLine, (2 * 12000 * 120) / 16000);
  EXPECT_EQ(config.lowpassLineLFE, LFE_LOWPASS_LINE);
  EXPECT_EQ(config.clipEnergy, static_cast<FIXP_DBL>(0x773593ff));
  EXPECT_GT(config.sfbCnt, 0);
  EXPECT_GE(config.sfbActive, 1);
  EXPECT_EQ(config.sfbMaskHighFactor[0], static_cast<FIXP_DBL>(0));
  EXPECT_EQ(config.sfbMaskLowFactor[config.sfbCnt - 1],
            static_cast<FIXP_DBL>(0));
}

TEST(FDKaacEncInitPsyConfigurationTest,
     InitializesHalfScaleReducedFrameLongWindowConfiguration) {
  PSY_CONFIGURATION config;

  ASSERT_EQ(FDKaacEnc_InitPsyConfiguration(96000, 24000, 12000, LONG_WINDOW,
                                           256, 0, 0, &config, FB_LD),
            AAC_ENC_OK);

  EXPECT_EQ(config.granuleLength, 256);
  EXPECT_EQ(config.filterbank, FB_LD);
  EXPECT_EQ(config.allowIS, 0);
  EXPECT_EQ(config.allowMS, 0);
  EXPECT_EQ(config.lowpassLine, (2 * 12000 * 256) / 24000);
  EXPECT_EQ(config.lowpassLineLFE, LFE_LOWPASS_LINE);
  EXPECT_GT(config.sfbCnt, 0);
}

TEST(FDKaacEncInitPsyConfigurationTest,
     KeepsAtLeastOneActiveBandWhenBandwidthIsZero) {
  PSY_CONFIGURATION config;

  ASSERT_EQ(FDKaacEnc_InitPsyConfiguration(64000, 44100, 0, LONG_WINDOW, 1024,
                                           0, 0, &config, FB_LC),
            AAC_ENC_OK);

  EXPECT_EQ(config.lowpassLine, 0);
  EXPECT_EQ(config.sfbActive, config.sfbActiveLFE);
  EXPECT_GT(config.sfbActiveLFE, 1);
}
