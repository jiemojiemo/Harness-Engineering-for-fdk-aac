#include <gtest/gtest.h>

#include "fram_gen.h"

namespace {

const FREQ_RES kFixFixFreqRes[2] = {FREQ_RES_LOW, FREQ_RES_HIGH};
const int kHeAacTuning[6] = {0, 2, 4, 0, 0, 0};
const int kEldTuning[6] = {0, 2, 3, 0, 0, 0};

}  // namespace

TEST(FDKsbrEncInitFrameInfoGeneratorTest, InitializesLowDelayGridConstants) {
  SBR_ENVELOPE_FRAME frame = {};

  FDKsbrEnc_initFrameInfoGenerator(&frame, 1, 2, 1, NUMBER_TIME_SLOTS_512LD,
                                   kFixFixFreqRes, 1, 1);

  EXPECT_EQ(frame.frameClassOld, FIXFIX);
  EXPECT_EQ(frame.spreadFlag, 0);
  EXPECT_EQ(frame.allowSpread, 1);
  EXPECT_EQ(frame.numEnvStatic, 2);
  EXPECT_EQ(frame.staticFraming, 1);
  EXPECT_EQ(frame.freq_res_fixfix[0], FREQ_RES_LOW);
  EXPECT_EQ(frame.freq_res_fixfix[1], FREQ_RES_HIGH);
  EXPECT_EQ(frame.fResTransIsLow, 1);
  EXPECT_EQ(frame.SbrGrid.numberTimeSlots, NUMBER_TIME_SLOTS_512LD);
  EXPECT_EQ(frame.SbrGrid.bufferFrameStart, 0);
  EXPECT_EQ(frame.frameMiddleSlot, FRAME_MIDDLE_SLOT_512LD);
  EXPECT_EQ(frame.dmin, 2);
  EXPECT_EQ(frame.dmax, 16);
}

TEST(FDKsbrEncInitFrameInfoGeneratorTest, InitializesStandard2048GridConstants) {
  SBR_ENVELOPE_FRAME frame = {};

  FDKsbrEnc_initFrameInfoGenerator(&frame, 0, 1, 0, NUMBER_TIME_SLOTS_2048,
                                   kFixFixFreqRes, 0, 0);

  EXPECT_EQ(frame.allowSpread, 0);
  EXPECT_EQ(frame.numEnvStatic, 1);
  EXPECT_EQ(frame.staticFraming, 0);
  EXPECT_EQ(frame.SbrGrid.numberTimeSlots, NUMBER_TIME_SLOTS_2048);
  EXPECT_EQ(frame.SbrGrid.bufferFrameStart, 0);
  EXPECT_EQ(frame.frameMiddleSlot, FRAME_MIDDLE_SLOT_2048);
  EXPECT_EQ(frame.dmin, 4);
  EXPECT_EQ(frame.dmax, 12);
}

TEST(FDKsbrEncFrameInfoGeneratorStaticTest,
     EmitsFourEnvelopeFrameFor2048Slots) {
  SBR_ENVELOPE_FRAME frame = {};
  UCHAR transientInfo[2] = {0, 0};
  UCHAR previousTransientInfo[2] = {0, 0};
  FDKsbrEnc_initFrameInfoGenerator(&frame, 0, 4, 1, NUMBER_TIME_SLOTS_2048,
                                   kFixFixFreqRes, 0, 0);

  HANDLE_SBR_FRAME_INFO info = FDKsbrEnc_frameInfoGenerator(
      &frame, transientInfo, 0, previousTransientInfo, 0, kHeAacTuning);

  ASSERT_EQ(info, &frame.SbrFrameInfo);
  EXPECT_EQ(info->nEnvelopes, 4);
  EXPECT_EQ(info->borders[0], 0);
  EXPECT_EQ(info->borders[1], 4);
  EXPECT_EQ(info->borders[2], 8);
  EXPECT_EQ(info->borders[3], 12);
  EXPECT_EQ(info->borders[4], 16);
  EXPECT_EQ(info->freqRes[0], FREQ_RES_HIGH);
  EXPECT_EQ(info->freqRes[1], FREQ_RES_HIGH);
  EXPECT_EQ(info->freqRes[2], FREQ_RES_HIGH);
  EXPECT_EQ(info->freqRes[3], FREQ_RES_HIGH);
  EXPECT_EQ(info->shortEnv, 0);
  EXPECT_EQ(info->nNoiseEnvelopes, 2);
  EXPECT_EQ(info->bordersNoise[0], 0);
  EXPECT_EQ(info->bordersNoise[1], 8);
  EXPECT_EQ(info->bordersNoise[2], 16);
  EXPECT_EQ(frame.SbrGrid.frameClass, FIXFIX);
  EXPECT_EQ(frame.SbrGrid.bs_num_env, 4);
}

TEST(FDKsbrEncFrameInfoGeneratorStaticTest,
     EmitsSingleEnvelopeFrameFor1152Slots) {
  SBR_ENVELOPE_FRAME frame = {};
  UCHAR transientInfo[2] = {7, 1};
  UCHAR previousTransientInfo[2] = {0, 0};
  FDKsbrEnc_initFrameInfoGenerator(&frame, 0, 1, 1, NUMBER_TIME_SLOTS_1152,
                                   kFixFixFreqRes, 0, 0);

  HANDLE_SBR_FRAME_INFO info = FDKsbrEnc_frameInfoGenerator(
      &frame, transientInfo, 0, previousTransientInfo, 0, kHeAacTuning);

  EXPECT_EQ(info->nEnvelopes, 1);
  EXPECT_EQ(info->borders[0], 0);
  EXPECT_EQ(info->borders[1], 9);
  EXPECT_EQ(info->freqRes[0], FREQ_RES_LOW);
  EXPECT_EQ(info->shortEnv, 0);
  EXPECT_EQ(info->nNoiseEnvelopes, 1);
  EXPECT_EQ(info->bordersNoise[0], 0);
  EXPECT_EQ(info->bordersNoise[1], 9);
  EXPECT_EQ(frame.SbrGrid.frameClass, FIXFIX);
  EXPECT_EQ(frame.SbrGrid.bs_num_env, 1);
}

TEST(FDKsbrEncFrameInfoGeneratorLowDelayTest,
     EmitsFixFixOnlyFrameForTransient) {
  SBR_ENVELOPE_FRAME frame = {};
  UCHAR transientInfo[2] = {2, 1};
  UCHAR previousTransientInfo[2] = {0, 0};
  FDKsbrEnc_initFrameInfoGenerator(&frame, 0, 1, 0, NUMBER_TIME_SLOTS_512LD,
                                   kFixFixFreqRes, 1, 1);

  HANDLE_SBR_FRAME_INFO info = FDKsbrEnc_frameInfoGenerator(
      &frame, transientInfo, 0, previousTransientInfo, 1, kEldTuning);

  EXPECT_EQ(info->nEnvelopes, 3);
  EXPECT_EQ(info->borders[0], 0);
  EXPECT_EQ(info->borders[1], 2);
  EXPECT_EQ(info->borders[2], 4);
  EXPECT_EQ(info->borders[3], 8);
  EXPECT_EQ(info->freqRes[0], FREQ_RES_LOW);
  EXPECT_EQ(info->freqRes[1], FREQ_RES_LOW);
  EXPECT_EQ(info->freqRes[2], FREQ_RES_LOW);
  EXPECT_EQ(info->shortEnv, 1);
  EXPECT_EQ(info->nNoiseEnvelopes, 2);
  EXPECT_EQ(info->bordersNoise[0], 0);
  EXPECT_EQ(info->bordersNoise[1], 2);
  EXPECT_EQ(info->bordersNoise[2], 8);
  EXPECT_EQ(frame.SbrGrid.frameClass, FIXFIXonly);
  EXPECT_EQ(frame.SbrGrid.bs_abs_bord, 2);
  EXPECT_EQ(frame.SbrGrid.bs_num_env, 3);
}
