#include <array>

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

struct BitstreamHarness {
  std::array<UCHAR, 64> buffer = {};
  FDK_BITSTREAM writer = {};
  FDK_BITSTREAM reader = {};

  BitstreamHarness() {
    FDKinitBitStream(&writer, buffer.data(), buffer.size(), 0, BS_WRITER);
  }

  void Write(ULONG value, UINT bits) { FDKwriteBits(&writer, value, bits); }

  HANDLE_FDK_BITSTREAM ResetReader() {
    FDKinitBitStream(&reader, buffer.data(), buffer.size(),
                     FDKgetValidBits(&writer), BS_READER);
    return &reader;
  }
};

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

TEST(EnvExtrHeaderDataTest, ConfigChangeModeSkipsHeaderPayloadWithoutMutating) {
  SBR_HEADER_DATA header = {};
  header.bs_data.startFreq = 4;
  header.bs_data.stopFreq = 2;
  header.bs_data.freqScale = 1;
  header.bs_info.xover_band = 3;
  BitstreamHarness harness;
  harness.Write(1, 1);
  harness.Write(0xab, 8);
  harness.Write(5, 3);
  harness.Write(3, 2);
  harness.Write(1, 1);
  harness.Write(1, 1);
  harness.Write(0x1f, 5);
  harness.Write(0x3f, 6);

  EXPECT_EQ(sbrGetHeaderData_for_test(&header, harness.ResetReader(), 0, 1,
                                      AC_CM_DET_CFG_CHANGE),
            HEADER_OK);

  EXPECT_EQ(header.bs_data.startFreq, 4);
  EXPECT_EQ(header.bs_data.stopFreq, 2);
  EXPECT_EQ(header.bs_data.freqScale, 1);
  EXPECT_EQ(header.bs_info.xover_band, 3);
}

TEST(EnvExtrHeaderDataTest, ReadsExtraFieldsAndReturnsOkWhenHeaderIsStable) {
  SBR_HEADER_DATA header = {};
  header.syncState = SBR_HEADER;
  header.bs_info.xover_band = 3;
  header.bs_data.startFreq = 6;
  header.bs_data.stopFreq = 7;
  header.bs_data.freqScale = 1;
  header.bs_data.alterScale = 0;
  header.bs_data.noise_bands = 3;
  BitstreamHarness harness;
  harness.Write(1, 1);
  harness.Write(6, 4);
  harness.Write(7, 4);
  harness.Write(3, 3);
  harness.Write(0, 2);
  harness.Write(1, 1);
  harness.Write(1, 1);
  harness.Write(1, 2);
  harness.Write(0, 1);
  harness.Write(3, 2);
  harness.Write(1, 2);
  harness.Write(2, 2);
  harness.Write(1, 1);
  harness.Write(0, 1);

  EXPECT_EQ(sbrGetHeaderData_for_test(&header, harness.ResetReader(), 0, 1, 0),
            HEADER_OK);

  EXPECT_EQ(header.bs_info.ampResolution, 1);
  EXPECT_EQ(header.bs_data.startFreq, 6);
  EXPECT_EQ(header.bs_data.stopFreq, 7);
  EXPECT_EQ(header.bs_data.limiterBands, 1);
  EXPECT_EQ(header.bs_data.limiterGains, 2);
  EXPECT_EQ(header.bs_data.interpolFreq, 1);
  EXPECT_EQ(header.bs_data.smoothingLength, 0);
}

TEST(EnvExtrHeaderDataTest, WritesUsacDefaultHeaderWhenNoSbrDataIsPresent) {
  SBR_HEADER_DATA header = {};
  BitstreamHarness harness;
  harness.Write(5, 4);
  harness.Write(9, 4);
  harness.Write(0, 1);
  harness.Write(0, 1);

  EXPECT_EQ(sbrGetHeaderData_for_test(&header, harness.ResetReader(),
                                      SBRDEC_SYNTAX_USAC, 0, 0),
            HEADER_RESET);

  EXPECT_EQ(header.bs_dflt.startFreq, 5);
  EXPECT_EQ(header.bs_dflt.stopFreq, 9);
  EXPECT_EQ(header.bs_dflt.freqScale, 2);
  EXPECT_EQ(header.bs_dflt.noise_bands, 2);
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

TEST(EnvExtrSyntheticCodedDataTest, ClearsHarmonicsWhenFlagIsUnset) {
  SBR_HEADER_DATA header = {};
  SBR_FRAME_DATA frame = {};
  frame.addHarmonics[0] = 0xffffffffu;
  frame.addHarmonics[1] = 0xffffffffu;
  BitstreamHarness harness;
  harness.Write(0, 1);

  EXPECT_EQ(sbrGetSyntheticCodedData_for_test(&header, &frame,
                                              harness.ResetReader(), 0),
            1);

  for (int i = 0; i < ADD_HARMONICS_FLAGS_SIZE; ++i) {
    EXPECT_EQ(frame.addHarmonics[i], 0u);
  }
}

TEST(EnvExtrSyntheticCodedDataTest,
     ReadsWideHarmonicFlagsAndUsacSinusoidalPosition) {
  SBR_HEADER_DATA header = {};
  header.freqBandData.nSfb[1] = 35;
  header.bs_info.pvc_mode = 1;
  SBR_FRAME_DATA frame = {};
  BitstreamHarness harness;
  harness.Write(1, 1);
  harness.Write(0x80000000u, 32);
  harness.Write(5, 3);
  harness.Write(1, 1);
  harness.Write(17, 5);

  EXPECT_EQ(sbrGetSyntheticCodedData_for_test(
                &header, &frame, harness.ResetReader(), SBRDEC_SYNTAX_USAC),
            36);

  EXPECT_EQ(frame.addHarmonics[0], 0x80000000u);
  EXPECT_EQ(frame.addHarmonics[1], 5u << 29);
  EXPECT_EQ(frame.sinusoidal_position, 17);
}

TEST(EnvExtrDirectionControlDataTest, HonorsUsacIndepAndPvcEnvelopeRules) {
  SBR_FRAME_DATA frame = {};
  frame.frameInfo.nEnvelopes = 3;
  frame.frameInfo.nNoiseEnvelopes = 2;
  BitstreamHarness harness;
  harness.Write(1, 1);
  harness.Write(0, 1);
  harness.Write(1, 1);

  sbrGetDirectionControlData_for_test(
      &frame, harness.ResetReader(),
      SBRDEC_SYNTAX_USAC | SBRDEC_USAC_INDEP, 0);

  EXPECT_EQ(frame.domain_vec[0], 0);
  EXPECT_EQ(frame.domain_vec[1], 1);
  EXPECT_EQ(frame.domain_vec[2], 0);
  EXPECT_EQ(frame.domain_vec_noise[0], 0);
  EXPECT_EQ(frame.domain_vec_noise[1], 1);

  frame.domain_vec[0] = 9;
  frame.domain_vec[1] = 8;
  frame.domain_vec[2] = 7;
  BitstreamHarness pvcHarness;
  pvcHarness.Write(1, 1);

  sbrGetDirectionControlData_for_test(
      &frame, pvcHarness.ResetReader(),
      SBRDEC_SYNTAX_USAC | SBRDEC_USAC_INDEP, 1);

  EXPECT_EQ(frame.domain_vec[0], 9);
  EXPECT_EQ(frame.domain_vec[1], 8);
  EXPECT_EQ(frame.domain_vec[2], 7);
  EXPECT_EQ(frame.domain_vec_noise[0], 0);
  EXPECT_EQ(frame.domain_vec_noise[1], 1);
}

TEST(EnvExtrNoiseFloorDataTest, ReadsDirectNoiseForLevelAndBalanceCoupling) {
  SBR_HEADER_DATA header = {};
  header.freqBandData.nNfb = 1;
  SBR_FRAME_DATA frame = {};
  frame.frameInfo.nNoiseEnvelopes = 2;
  frame.domain_vec_noise[0] = 0;
  frame.domain_vec_noise[1] = 0;
  frame.coupling = COUPLING_OFF;
  BitstreamHarness levelHarness;
  levelHarness.Write(17, 5);
  levelHarness.Write(4, 5);

  sbrGetNoiseFloorData_for_test(&header, &frame, levelHarness.ResetReader());

  EXPECT_EQ(frame.sbrNoiseFloorLevel[0], 17);
  EXPECT_EQ(frame.sbrNoiseFloorLevel[1], 4);

  frame = {};
  frame.frameInfo.nNoiseEnvelopes = 1;
  frame.coupling = COUPLING_BAL;
  BitstreamHarness balanceHarness;
  balanceHarness.Write(6, 5);

  sbrGetNoiseFloorData_for_test(&header, &frame, balanceHarness.ResetReader());

  EXPECT_EQ(frame.sbrNoiseFloorLevel[0], 12);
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

TEST(EnvExtrPvcEnvelopeTest, ReusesPreviousIdForVariableGrid) {
  SBR_HEADER_DATA header = {};
  header.pvcIDprev = 77;
  SBR_FRAME_DATA frame = {};
  BitstreamHarness reuseHarness;
  reuseHarness.Write(0, PVC_DIVMODE_BITS);
  reuseHarness.Write(1, 1);
  reuseHarness.Write(1, 1);

  ASSERT_EQ(sbrGetPvcEnvelope(&header, &frame, reuseHarness.ResetReader(),
                              0, 1),
            1);

  EXPECT_EQ(frame.ns, 4);
  EXPECT_EQ(frame.pvcID[0], 77);
  EXPECT_EQ(frame.pvcID[PVC_NTIMESLOT - 1], 77);
  EXPECT_EQ(header.pvcIDprev, 77);
  EXPECT_EQ(frame.iTESactive, 0);
}

TEST(EnvExtrPvcEnvelopeTest, RejectsOverlongVariableGrid) {
  SBR_HEADER_DATA header = {};
  SBR_FRAME_DATA frame = {};
  BitstreamHarness invalidHarness;
  invalidHarness.Write(3, PVC_DIVMODE_BITS);
  invalidHarness.Write(0, 1);
  invalidHarness.Write(12, PVC_PVCID_BITS);
  invalidHarness.Write(15, 4);

  EXPECT_EQ(sbrGetPvcEnvelope(&header, &frame, invalidHarness.ResetReader(),
                              0, 1),
            0);
}

TEST(EnvExtrPvcEnvelopeTest, ReadsFixedGridPvcIds) {
  SBR_HEADER_DATA header = {};
  header.pvcIDprev = 9;
  SBR_FRAME_DATA frame = {};
  BitstreamHarness harness;
  harness.Write(4, PVC_DIVMODE_BITS);
  harness.Write(0, 1);
  harness.Write(1, 1);
  harness.Write(3, PVC_PVCID_BITS);
  harness.Write(0, 1);

  ASSERT_EQ(sbrGetPvcEnvelope(&header, &frame, harness.ResetReader(),
                              0, 2),
            1);

  EXPECT_EQ(frame.ns, 12);
  EXPECT_EQ(frame.pvcID[0], 3);
  EXPECT_EQ(frame.pvcID[7], 3);
  EXPECT_EQ(frame.pvcID[15], 3);
}

TEST(EnvExtrEnvelopeDataTest, ReadsBalanceEnvelopeAndUsacInterTesFlags) {
  SBR_HEADER_DATA header = {};
  header.bs_info.ampResolution = 1;
  header.freqBandData.nSfb[0] = 1;
  header.freqBandData.nSfb[1] = 1;
  SBR_FRAME_DATA frame = {};
  frame.coupling = COUPLING_BAL;
  frame.frameInfo.frameClass = 1;
  frame.frameInfo.nEnvelopes = 2;
  frame.frameInfo.freqRes[0] = 0;
  frame.frameInfo.freqRes[1] = 1;
  frame.domain_vec[0] = 0;
  frame.domain_vec[1] = 0;
  BitstreamHarness harness;
  harness.Write(7, 5);
  harness.Write(1, 1);
  harness.Write(2, 2);
  harness.Write(3, 5);
  harness.Write(0, 1);

  ASSERT_EQ(sbrGetEnvelope(&header, &frame, harness.ResetReader(),
                           SBRDEC_SYNTAX_USAC | SBRDEC_USAC_ITES),
            1);

  EXPECT_EQ(frame.nScaleFactors, 2);
  EXPECT_EQ(frame.ampResolutionCurrentFrame, 1);
  EXPECT_EQ(frame.iEnvelope[0], 14);
  EXPECT_EQ(frame.iEnvelope[1], 6);
  EXPECT_EQ(frame.iTESactive, 1);
  EXPECT_EQ(frame.interTempShapeMode[0], 2);
  EXPECT_EQ(frame.interTempShapeMode[1], 0);
}

TEST(EnvExtrFrameInfoTest, ExtractsFixVarGrid) {
  SBR_HEADER_DATA header = {};
  header.numberTimeSlots = 16;
  SBR_FRAME_DATA frame = {};
  BitstreamHarness fixVar;
  fixVar.Write(1, 2);
  fixVar.Write(1, 2);
  fixVar.Write(1, 2);
  fixVar.Write(0, 2);
  fixVar.Write(2, 2);
  fixVar.Write(1, 1);
  fixVar.Write(0, 1);

  ASSERT_EQ(extractFrameInfo_for_test(fixVar.ResetReader(), &header, &frame,
                                      1, 0),
            1);

  EXPECT_EQ(frame.frameInfo.frameClass, 1);
  EXPECT_EQ(frame.frameInfo.nEnvelopes, 2);
  EXPECT_EQ(frame.frameInfo.borders[0], 0);
  EXPECT_EQ(frame.frameInfo.borders[1], 15);
  EXPECT_EQ(frame.frameInfo.borders[2], 17);
  EXPECT_EQ(frame.frameInfo.tranEnv, 1);
  EXPECT_EQ(frame.frameInfo.freqRes[0], 0);
  EXPECT_EQ(frame.frameInfo.freqRes[1], 1);
}

TEST(EnvExtrFrameInfoTest, ExtractsVarFixGrid) {
  SBR_HEADER_DATA header = {};
  header.numberTimeSlots = 16;
  SBR_FRAME_DATA frame = {};
  BitstreamHarness varFix;
  varFix.Write(2, 2);
  varFix.Write(1, 2);
  varFix.Write(1, 2);
  varFix.Write(0, 2);
  varFix.Write(2, 2);
  varFix.Write(0, 1);
  varFix.Write(1, 1);

  ASSERT_EQ(extractFrameInfo_for_test(varFix.ResetReader(), &header, &frame,
                                      1, 0),
            1);

  EXPECT_EQ(frame.frameInfo.frameClass, 2);
  EXPECT_EQ(frame.frameInfo.nEnvelopes, 2);
  EXPECT_EQ(frame.frameInfo.borders[0], 1);
  EXPECT_EQ(frame.frameInfo.borders[1], 3);
  EXPECT_EQ(frame.frameInfo.borders[2], 16);
  EXPECT_EQ(frame.frameInfo.tranEnv, 1);
  EXPECT_EQ(frame.frameInfo.freqRes[0], 0);
  EXPECT_EQ(frame.frameInfo.freqRes[1], 1);
}

TEST(EnvExtrFrameInfoTest, ExtractsVarVarGrid) {
  SBR_HEADER_DATA header = {};
  header.numberTimeSlots = 16;
  SBR_FRAME_DATA frame = {};
  BitstreamHarness varVar;
  varVar.Write(3, 2);
  varVar.Write(1, 2);
  varVar.Write(1, 2);
  varVar.Write(1, 2);
  varVar.Write(1, 2);
  varVar.Write(0, 2);
  varVar.Write(0, 2);
  varVar.Write(2, 2);
  varVar.Write(1, 1);
  varVar.Write(0, 1);
  varVar.Write(1, 1);

  ASSERT_EQ(extractFrameInfo_for_test(varVar.ResetReader(), &header, &frame,
                                      1, 0),
            1);

  EXPECT_EQ(frame.frameInfo.frameClass, 3);
  EXPECT_EQ(frame.frameInfo.nEnvelopes, 3);
  EXPECT_EQ(frame.frameInfo.borders[0], 1);
  EXPECT_EQ(frame.frameInfo.borders[1], 3);
  EXPECT_EQ(frame.frameInfo.borders[2], 15);
  EXPECT_EQ(frame.frameInfo.borders[3], 17);
  EXPECT_EQ(frame.frameInfo.tranEnv, 2);
}

TEST(EnvExtrFrameInfoTest, RejectsInvalidLowDelayGrid) {
  SBR_HEADER_DATA header = {};
  header.numberTimeSlots = 15;
  SBR_FRAME_DATA frame = {};
  BitstreamHarness invalidLowDelay;
  invalidLowDelay.Write(1, 1);
  invalidLowDelay.Write(15, 4);

  EXPECT_EQ(extractFrameInfo_for_test(
                invalidLowDelay.ResetReader(), &header, &frame, 1,
                SBRDEC_ELD_GRID),
            0);
}

TEST(EnvExtrPvcFrameInfoTest, HandlesValidVariableLengthFrame) {
  SBR_HEADER_DATA header = {};
  header.bs_info.pvc_mode = 1;
  SBR_FRAME_DATA frame = {};
  SBR_PREV_FRAME_DATA prev = {};
  prev.prevFrameInfo.nEnvelopes = 1;
  prev.prevFrameInfo.borders[1] = 18;
  BitstreamHarness valid;
  valid.Write(5, 4);
  valid.Write(1, 1);
  valid.Write(1, 2);

  ASSERT_EQ(extractPvcFrameInfo_for_test(valid.ResetReader(), &header, &frame,
                                         &prev, 0, 0),
            1);

  EXPECT_EQ(frame.frameInfo.noisePosition, 5);
  EXPECT_EQ(frame.frameInfo.varLength, 2);
  EXPECT_EQ(frame.frameInfo.nEnvelopes, 2);
  EXPECT_EQ(frame.frameInfo.borders[0], 2);
  EXPECT_EQ(frame.frameInfo.borders[1], 5);
  EXPECT_EQ(frame.frameInfo.borders[2], 18);
  EXPECT_EQ(frame.frameInfo.pvcBorders[0], 2);
  EXPECT_EQ(frame.frameInfo.pvcBorders[1], 5);
  EXPECT_EQ(frame.frameInfo.pvcBorders[2], 16);
}

TEST(EnvExtrPvcFrameInfoTest, RejectsReservedVariableLength) {
  SBR_HEADER_DATA header = {};
  header.bs_info.pvc_mode = 1;
  SBR_FRAME_DATA frame = {};
  SBR_PREV_FRAME_DATA prev = {};
  BitstreamHarness reserved;
  reserved.Write(0, 4);
  reserved.Write(1, 1);
  reserved.Write(3, 2);

  EXPECT_EQ(extractPvcFrameInfo_for_test(reserved.ResetReader(), &header,
                                         &frame, &prev, 1, 0),
            0);
  EXPECT_EQ(frame.frameInfo.varLength, 0);
}

}  // namespace
