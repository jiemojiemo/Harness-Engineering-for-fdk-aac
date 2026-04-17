#include <gtest/gtest.h>

#define sbrdec_mapToStdSampleRate sbrdec_mapToStdSampleRate_for_test
#define initHeaderData initHeaderData_for_test
#define initSbrPrevFrameData initSbrPrevFrameData_for_test
#define sbrGetHeaderData sbrGetHeaderData_for_test
#define sbrGetSyntheticCodedData sbrGetSyntheticCodedData_for_test
#define sbrGetChannelElement sbrGetChannelElement_for_test
#define sbrGetDirectionControlData sbrGetDirectionControlData_for_test
#define sbrGetNoiseFloorData sbrGetNoiseFloorData_for_test
#define extractPvcFrameInfo extractPvcFrameInfo_for_test
#define extractFrameInfo extractFrameInfo_for_test
#include "../../libSBRdec/src/env_extr.cpp"
#undef sbrdec_mapToStdSampleRate
#undef initHeaderData
#undef initSbrPrevFrameData
#undef sbrGetHeaderData
#undef sbrGetSyntheticCodedData
#undef sbrGetChannelElement
#undef sbrGetDirectionControlData
#undef sbrGetNoiseFloorData
#undef extractPvcFrameInfo
#undef extractFrameInfo

namespace {

TEST(EnvExtrSampleRateMappingTest, MapsStandardAndUsacSampleRatesToExpectedBuckets) {
  EXPECT_EQ(sbrdec_mapToStdSampleRate_for_test(8000, 0), 8000u);
  EXPECT_EQ(sbrdec_mapToStdSampleRate_for_test(42000, 0), 44100u);
  EXPECT_EQ(sbrdec_mapToStdSampleRate_for_test(92017, 0), 96000u);

  EXPECT_EQ(sbrdec_mapToStdSampleRate_for_test(16000, 1), 16000u);
  EXPECT_EQ(sbrdec_mapToStdSampleRate_for_test(42000, 1), 44100u);
  EXPECT_EQ(sbrdec_mapToStdSampleRate_for_test(93000, 1), 96000u);
}

TEST(EnvExtrInitHeaderDataTest, InitializesDefaultsForSingleRateAndQuarterRateModes) {
  {
    SBR_HEADER_DATA header = {};

    ASSERT_EQ(initHeaderData_for_test(&header, 48000, 48000, 1, 1024, 0, 1),
              SBRDEC_OK);

    EXPECT_EQ(header.sbrProcSmplRate, 96000u);
    EXPECT_EQ(header.numberOfAnalysisBands, 32);
    EXPECT_EQ(header.timeStep, 2);
    EXPECT_EQ(header.numberTimeSlots, 16);
    EXPECT_EQ(header.freqBandData.freqBandTable[0], header.freqBandData.freqBandTableLo);
    EXPECT_EQ(header.freqBandData.freqBandTable[1], header.freqBandData.freqBandTableHi);
    EXPECT_EQ(header.bs_data.startFreq, 7);
    EXPECT_EQ(header.bs_data.stopFreq, 3);
    EXPECT_EQ(header.bs_data.freqScale, 0);
    EXPECT_EQ(header.bs_data.alterScale, 1);
    EXPECT_EQ(header.bs_data.interpolFreq, 1);
  }

  {
    SBR_HEADER_DATA header = {};

    ASSERT_EQ(initHeaderData_for_test(&header, 12000, 48000, 1, 1024, 0, 1),
              SBRDEC_OK);

    EXPECT_EQ(header.sbrProcSmplRate, 48000u);
    EXPECT_EQ(header.numberOfAnalysisBands, 16);
    EXPECT_EQ(header.timeStep, 4);
    EXPECT_EQ(header.numberTimeSlots, 16);
  }
}

TEST(EnvExtrInitHeaderDataTest, RejectsUnsupportedRateRatioAndTooManyTimeSlots) {
  {
    SBR_HEADER_DATA header = {};

    EXPECT_EQ(initHeaderData_for_test(&header, 30000, 48000, 1, 1024, 0, 1),
              SBRDEC_UNSUPPORTED_CONFIG);
  }

  {
    SBR_HEADER_DATA header = {};

    EXPECT_EQ(initHeaderData_for_test(&header, 12000, 48000, 1, 4096, 0, 1),
              SBRDEC_UNSUPPORTED_CONFIG);
  }
}

TEST(EnvExtrInitHeaderDataTest, UsesSyntaxFlagsAndEldGridWithoutDefaultOverwrite) {
  SBR_HEADER_DATA header = {};
  header.bs_data.startFreq = 9;
  header.bs_data.stopFreq = 8;

  ASSERT_EQ(initHeaderData_for_test(&header, 24000, 24000, 1, 480,
                                    SBRDEC_SYNTAX_USAC | SBRDEC_ELD_GRID, 0),
            SBRDEC_OK);

  EXPECT_EQ(header.sbrProcSmplRate, 48000u);
  EXPECT_EQ(header.timeStep, 1);
  EXPECT_EQ(header.numberTimeSlots, 15);
  EXPECT_EQ(header.bs_data.startFreq, 9);
  EXPECT_EQ(header.bs_data.stopFreq, 8);
}

TEST(EnvExtrPrevFrameDataTest, ClearsPreviousLevelsAndResetsFrameState) {
  SBR_PREV_FRAME_DATA prev = {};
  prev.sfb_nrg_prev[0] = FL2FXCONST_SGL(1.0f);
  prev.prevNoiseLevel[0] = FL2FXCONST_SGL(1.0f);
  prev.sbr_invf_mode[0] = INVF_HIGH_LEVEL;
  prev.coupling = COUPLING_BAL;
  prev.ampRes = 1;
  prev.prevFrameInfo.nEnvelopes = 3;

  initSbrPrevFrameData_for_test(&prev, 12);

  EXPECT_EQ(prev.sfb_nrg_prev[0], (FIXP_SGL)0);
  EXPECT_EQ(prev.prevNoiseLevel[0], (FIXP_SGL)0);
  EXPECT_EQ(prev.sbr_invf_mode[0], INVF_OFF);
  EXPECT_EQ(prev.stopPos, 12);
  EXPECT_EQ(prev.coupling, COUPLING_OFF);
  EXPECT_EQ(prev.ampRes, 0);
  EXPECT_EQ(prev.prevFrameInfo.nEnvelopes, 0);
}

static FRAME_INFO MakeValidFrameInfo() {
  FRAME_INFO info = {};
  info.nEnvelopes = 2;
  info.borders[0] = 1;
  info.borders[1] = 3;
  info.borders[2] = 8;
  info.tranEnv = 1;
  info.nNoiseEnvelopes = 1;
  info.bordersNoise[0] = 1;
  info.bordersNoise[1] = 8;
  return info;
}

TEST(EnvExtrCheckFrameInfoTest, AcceptsValidFrameLayoutAndRejectsInvalidBounds) {
  FRAME_INFO info = MakeValidFrameInfo();

  EXPECT_EQ(checkFrameInfo(&info, 8, 6, 2), 1);

  info.nEnvelopes = 0;
  EXPECT_EQ(checkFrameInfo(&info, 8, 6, 2), 0);

  info = MakeValidFrameInfo();
  info.nNoiseEnvelopes = MAX_NOISE_ENVELOPES + 1;
  EXPECT_EQ(checkFrameInfo(&info, 8, 6, 2), 0);

  info = MakeValidFrameInfo();
  EXPECT_EQ(checkFrameInfo(&info, 8, -1, 2), 0);

  info = MakeValidFrameInfo();
  EXPECT_EQ(checkFrameInfo(&info, 8, 6, 0), 0);

  info = MakeValidFrameInfo();
  info.borders[0] = 8;
  EXPECT_EQ(checkFrameInfo(&info, 8, 6, 2), 0);

  info = MakeValidFrameInfo();
  info.borders[2] = 12;
  EXPECT_EQ(checkFrameInfo(&info, 8, 6, 2), 0);
}

TEST(EnvExtrCheckFrameInfoTest, RejectsInvalidEnvelopeAndNoiseRelationships) {
  FRAME_INFO info = MakeValidFrameInfo();
  info.borders[1] = info.borders[0];
  EXPECT_EQ(checkFrameInfo(&info, 8, 6, 2), 0);

  info = MakeValidFrameInfo();
  info.tranEnv = 3;
  EXPECT_EQ(checkFrameInfo(&info, 8, 6, 2), 0);

  info = MakeValidFrameInfo();
  info.nEnvelopes = 1;
  info.nNoiseEnvelopes = 2;
  info.borders[1] = 8;
  info.bordersNoise[0] = 1;
  info.bordersNoise[1] = 4;
  info.bordersNoise[2] = 8;
  EXPECT_EQ(checkFrameInfo(&info, 8, 6, 2), 0);

  info = MakeValidFrameInfo();
  info.bordersNoise[0] = 0;
  EXPECT_EQ(checkFrameInfo(&info, 8, 6, 2), 0);

  info = MakeValidFrameInfo();
  info.bordersNoise[0] = 1;
  info.bordersNoise[1] = 3;
  EXPECT_EQ(checkFrameInfo(&info, 8, 6, 2), 0);

  info = MakeValidFrameInfo();
  info.nNoiseEnvelopes = 2;
  info.bordersNoise[0] = 1;
  info.bordersNoise[1] = 5;
  info.bordersNoise[2] = 8;
  EXPECT_EQ(checkFrameInfo(&info, 8, 6, 2), 0);
}

}  // namespace
