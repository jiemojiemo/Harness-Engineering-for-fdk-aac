#include <array>

#include <gtest/gtest.h>

#define FDKsbrEnc_SbrMissingHarmonicsDetectorQmf FDKsbrEnc_SbrMissingHarmonicsDetectorQmf_for_test
#define FDKsbrEnc_CreateSbrMissingHarmonicsDetector FDKsbrEnc_CreateSbrMissingHarmonicsDetector_for_test
#define FDKsbrEnc_InitSbrMissingHarmonicsDetector FDKsbrEnc_InitSbrMissingHarmonicsDetector_for_test
#define FDKsbrEnc_DeleteSbrMissingHarmonicsDetector FDKsbrEnc_DeleteSbrMissingHarmonicsDetector_for_test
#define FDKsbrEnc_ResetSbrMissingHarmonicsDetector FDKsbrEnc_ResetSbrMissingHarmonicsDetector_for_test
#include "../../libSBRenc/src/mh_det.cpp"
#undef FDKsbrEnc_SbrMissingHarmonicsDetectorQmf
#undef FDKsbrEnc_CreateSbrMissingHarmonicsDetector
#undef FDKsbrEnc_InitSbrMissingHarmonicsDetector
#undef FDKsbrEnc_DeleteSbrMissingHarmonicsDetector
#undef FDKsbrEnc_ResetSbrMissingHarmonicsDetector

namespace {

SBR_FRAME_INFO MakeFrameInfo(INT endBorder) {
  SBR_FRAME_INFO frameInfo = {};
  frameInfo.nEnvelopes = 1;
  frameInfo.borders[0] = 0;
  frameInfo.borders[1] = endBorder;
  frameInfo.freqRes[0] = FREQ_RES_HIGH;
  return frameInfo;
}

class MhDetFixture : public ::testing::Test {
 protected:
  SBR_MISSING_HARMONICS_DETECTOR detector_ = {};

  void SetUp() override {
    ASSERT_EQ(FDKsbrEnc_CreateSbrMissingHarmonicsDetector_for_test(&detector_, 0),
              0);
  }

  void TearDown() override {
    FDKsbrEnc_DeleteSbrMissingHarmonicsDetector_for_test(&detector_);
  }
};

TEST_F(MhDetFixture, InitConfiguresLowDelayAndRegularDetectorModes) {
  ASSERT_EQ(FDKsbrEnc_InitSbrMissingHarmonicsDetector_for_test(
                &detector_, 48000, 512, 4, 64, 2, 1, 2,
                SBR_SYNTAX_LOW_DELAY),
            0);
  EXPECT_EQ(detector_.transientPosOffset, FRAME_MIDDLE_SLOT_512LD);
  EXPECT_EQ(detector_.timeSlots, 16);
  ASSERT_NE(detector_.mhParams, nullptr);
  EXPECT_EQ(detector_.mhParams->deltaTime, 16);

  detector_.guideVectors[0].guideVectorDiff[0] = FL2FXCONST_DBL(0.5f);
  detector_.guideVectors[0].guideVectorOrig[0] = FL2FXCONST_DBL(0.25f);
  detector_.detectionVectors[0][0] = 1;
  detector_.guideVectors[0].guideVectorDetected[0] = 1;
  detector_.prevEnvelopeCompensation[0] = 3;
  detector_.guideScfb[0] = 2;

  ASSERT_EQ(FDKsbrEnc_InitSbrMissingHarmonicsDetector_for_test(
                &detector_, 44100, 1024, 4, 64, 2, 0, 1, 0),
            0);
  EXPECT_EQ(detector_.transientPosOffset, FRAME_MIDDLE_SLOT_2048);
  EXPECT_EQ(detector_.timeSlots, NUMBER_TIME_SLOTS_2048);
  ASSERT_NE(detector_.mhParams, nullptr);
  EXPECT_EQ(detector_.mhParams->deltaTime, 9);
  EXPECT_EQ(detector_.guideVectors[0].guideVectorDiff[0], FIXP_DBL(0));
  EXPECT_EQ(detector_.guideVectors[0].guideVectorOrig[0], FIXP_DBL(0));
  EXPECT_EQ(detector_.detectionVectors[0][0], 0);
  EXPECT_EQ(detector_.guideVectors[0].guideVectorDetected[0], 0);
  EXPECT_EQ(detector_.prevEnvelopeCompensation[0], 0);
  EXPECT_EQ(detector_.guideScfb[0], 0);
}

TEST_F(MhDetFixture, InitRejectsUnsupportedFrameSizes) {
  EXPECT_EQ(FDKsbrEnc_InitSbrMissingHarmonicsDetector_for_test(
                &detector_, 48000, 111, 4, 64, 2, 0, 1, 0),
            -1);
  EXPECT_EQ(FDKsbrEnc_InitSbrMissingHarmonicsDetector_for_test(
                &detector_, 48000, 111, 4, 64, 2, 0, 1,
                SBR_SYNTAX_LOW_DELAY),
            -1);
}

TEST_F(MhDetFixture, ResetExpandsAndShrinksGuideStateVectors) {
  ASSERT_EQ(FDKsbrEnc_InitSbrMissingHarmonicsDetector_for_test(
                &detector_, 44100, 1024, 3, 64, 2, 0, 1, 0),
            0);

  detector_.guideScfb[0] = 1;
  detector_.guideScfb[1] = 2;
  detector_.guideScfb[2] = 3;
  detector_.guideVectors[0].guideVectorDiff[0] = FL2FXCONST_DBL(0.125f);
  detector_.guideVectors[0].guideVectorDiff[1] = FL2FXCONST_DBL(0.25f);
  detector_.guideVectors[0].guideVectorDiff[2] = FL2FXCONST_DBL(0.5f);
  detector_.guideVectors[0].guideVectorOrig[0] = FL2FXCONST_DBL(0.0625f);
  detector_.guideVectors[0].guideVectorOrig[1] = FL2FXCONST_DBL(0.125f);
  detector_.guideVectors[0].guideVectorOrig[2] = FL2FXCONST_DBL(0.25f);
  detector_.guideVectors[0].guideVectorDetected[0] = 4;
  detector_.guideVectors[0].guideVectorDetected[1] = 5;
  detector_.guideVectors[0].guideVectorDetected[2] = 6;
  detector_.prevEnvelopeCompensation[0] = 7;
  detector_.prevEnvelopeCompensation[1] = 8;
  detector_.prevEnvelopeCompensation[2] = 9;

  ASSERT_EQ(FDKsbrEnc_ResetSbrMissingHarmonicsDetector_for_test(&detector_, 5), 0);
  EXPECT_EQ(detector_.guideScfb[0], 0);
  EXPECT_EQ(detector_.guideScfb[1], 0);
  EXPECT_EQ(detector_.guideScfb[2], 1);
  EXPECT_EQ(detector_.guideScfb[4], 3);
  EXPECT_EQ(detector_.guideVectors[0].guideVectorDiff[0], FIXP_DBL(0));
  EXPECT_EQ(detector_.guideVectors[0].guideVectorDiff[1], FIXP_DBL(0));
  EXPECT_EQ(detector_.guideVectors[0].guideVectorDiff[2], FL2FXCONST_DBL(0.125f));
  EXPECT_EQ(detector_.guideVectors[0].guideVectorOrig[4], FL2FXCONST_DBL(0.25f));
  EXPECT_EQ(detector_.guideVectors[0].guideVectorDetected[2], 4);
  EXPECT_EQ(detector_.guideVectors[0].guideVectorDetected[4], 6);
  EXPECT_EQ(detector_.prevEnvelopeCompensation[2], 7);
  EXPECT_EQ(detector_.prevEnvelopeCompensation[4], 9);

  ASSERT_EQ(FDKsbrEnc_ResetSbrMissingHarmonicsDetector_for_test(&detector_, 2), 0);
  EXPECT_EQ(detector_.guideScfb[0], 2);
  EXPECT_EQ(detector_.guideScfb[1], 3);
  EXPECT_EQ(detector_.guideVectors[0].guideVectorDiff[0], FL2FXCONST_DBL(0.25f));
  EXPECT_EQ(detector_.guideVectors[0].guideVectorDiff[1], FL2FXCONST_DBL(0.5f));
  EXPECT_EQ(detector_.guideVectors[0].guideVectorOrig[0], FL2FXCONST_DBL(0.125f));
  EXPECT_EQ(detector_.guideVectors[0].guideVectorOrig[1], FL2FXCONST_DBL(0.25f));
  EXPECT_EQ(detector_.guideVectors[0].guideVectorDetected[0], 5);
  EXPECT_EQ(detector_.guideVectors[0].guideVectorDetected[1], 6);
  EXPECT_EQ(detector_.prevEnvelopeCompensation[0], 8);
  EXPECT_EQ(detector_.prevEnvelopeCompensation[1], 9);
}

TEST_F(MhDetFixture, NewToneDetectionTracksCurrentTransientWindows) {
  ASSERT_EQ(FDKsbrEnc_InitSbrMissingHarmonicsDetector_for_test(
                &detector_, 44100, 1024, 4, 64, 2, 0, 4, 0),
            0);
  const SBR_FRAME_INFO frameInfo = MakeFrameInfo(16);
  INT detectionStartPos = -1;

  INT allowed = isDetectionOfNewToneAllowed(
      &frameInfo, &detectionStartPos, 4, 0, 0, 0, detector_.transientPosOffset,
      1, 0, detector_.mhParams->deltaTime, &detector_);
  EXPECT_EQ(allowed, 1);
  EXPECT_EQ(detectionStartPos, 2);
  EXPECT_EQ(detector_.previousTransientFlag, 1);
  EXPECT_EQ(detector_.previousTransientFrame, 1);
  EXPECT_EQ(detector_.previousTransientPos, 0);

  const INT lateTransientPos =
      frameInfo.borders[frameInfo.nEnvelopes] - detector_.transientPosOffset - 1;
  allowed = isDetectionOfNewToneAllowed(
      &frameInfo, &detectionStartPos, 4, 0, 0, 0, detector_.transientPosOffset,
      1, lateTransientPos, detector_.mhParams->deltaTime, &detector_);
  EXPECT_EQ(allowed, 1);
  EXPECT_EQ(detectionStartPos, 4);
  EXPECT_EQ(detector_.previousTransientPos, lateTransientPos);
}

TEST_F(MhDetFixture, NewToneDetectionAllowsCarryFromPreviousTransientFrame) {
  ASSERT_EQ(FDKsbrEnc_InitSbrMissingHarmonicsDetector_for_test(
                &detector_, 44100, 1024, 4, 64, 2, 0, 2, 0),
            0);
  const SBR_FRAME_INFO frameInfo = MakeFrameInfo(16);
  INT detectionStartPos = -1;

  INT allowed = isDetectionOfNewToneAllowed(
      &frameInfo, &detectionStartPos, 2, 0, 0, 1, detector_.transientPosOffset,
      0, 0, detector_.mhParams->deltaTime, &detector_);
  EXPECT_EQ(allowed, 1);
  EXPECT_EQ(detectionStartPos, 0);
  EXPECT_EQ(detector_.previousTransientFlag, 0);
  EXPECT_EQ(detector_.previousTransientFrame, 1);

  allowed = isDetectionOfNewToneAllowed(
      &frameInfo, &detectionStartPos, 2, 1, detector_.timeSlots, 0,
      detector_.transientPosOffset, 0, 0, detector_.mhParams->deltaTime,
      &detector_);
  EXPECT_EQ(allowed, 1);
  EXPECT_EQ(detectionStartPos, 0);
  EXPECT_EQ(detector_.previousTransientFrame, 0);
}

TEST(MhDetDiffTest, UsesRelaxedRatioWhenMappedSbrMaximumIsPresent) {
  FIXP_DBL tonality[MAX_FREQ_COEFFS] = {};
  FIXP_DBL diffMapped[MAX_FREQ_COEFFS] = {};
  UCHAR freqBandTable[] = {0, 2, 4};
  SCHAR indexVector[MAX_FREQ_COEFFS] = {};

  tonality[0] = FL2FXCONST_DBL(0.5f);
  tonality[1] = FL2FXCONST_DBL(0.0f);
  tonality[2] = FL2FXCONST_DBL(0.75f);
  tonality[3] = FL2FXCONST_DBL(0.125f);
  indexVector[0] = 2;
  indexVector[1] = 2;
  indexVector[2] = 1;
  indexVector[3] = 1;

  diff(tonality, diffMapped, freqBandTable, 2, indexVector);

  EXPECT_NE(diffMapped[0], FL2FXCONST_DBL(0.5f));
  EXPECT_EQ(diffMapped[1], FL2FXCONST_DBL(0.75f));
}

TEST(MhDetDetectionTest, CoversDifferenceGuideDecayAndSingleBandBranches) {
  UCHAR freqBandTable[] = {0, 2, 3, 4, 5};
  FIXP_DBL quotaBuffer[MAX_FREQ_COEFFS] = {};
  FIXP_DBL diffVec[MAX_FREQ_COEFFS] = {};
  FIXP_DBL sfmOrig[MAX_FREQ_COEFFS] = {};
  FIXP_DBL sfmSbr[MAX_FREQ_COEFFS] = {};
  UCHAR harmVec[MAX_FREQ_COEFFS] = {};
  std::array<FIXP_DBL, MAX_FREQ_COEFFS> guideVectorDiff = {};
  std::array<FIXP_DBL, MAX_FREQ_COEFFS> guideVectorOrig = {};
  std::array<UCHAR, MAX_FREQ_COEFFS> guideVectorDetected = {};
  std::array<FIXP_DBL, MAX_FREQ_COEFFS> newGuideVectorDiff = {};
  std::array<FIXP_DBL, MAX_FREQ_COEFFS> newGuideVectorOrig = {};
  std::array<UCHAR, MAX_FREQ_COEFFS> newGuideVectorDetected = {};

  quotaBuffer[0] = FL2FXCONST_DBL(0.9f);
  quotaBuffer[1] = FL2FXCONST_DBL(0.3f);
  quotaBuffer[2] = FL2FXCONST_DBL(0.9f);
  quotaBuffer[3] = FL2FXCONST_DBL(0.95f);
  diffVec[0] = paramsAac.thresHolds.thresHoldDiff;
  diffVec[0] += FL2FXCONST_DBL(0.1f);
  diffVec[1] = FL2FXCONST_DBL(0.0f);
  diffVec[2] = FL2FXCONST_DBL(0.0f);
  diffVec[3] = FL2FXCONST_DBL(0.0f);
  guideVectorDiff[1] = FL2FXCONST_DBL(0.5f);
  guideVectorOrig[1] = FL2FXCONST_DBL(0.5f);
  sfmSbr[1] = paramsAac.thresHolds.sfmThresSbr;
  sfmSbr[1] += FL2FXCONST_DBL(0.1f);
  sfmOrig[1] = FL2FXCONST_DBL(0.0f);
  sfmOrig[2] = FL2FXCONST_DBL(0.0f);
  diffVec[1] = paramsAac.thresHolds.invThresHoldTone >> 1;
  diffVec[2] = paramsAac.thresHolds.invThresHoldTone >> 1;

  GUIDE_VECTORS guideVectors = {guideVectorDiff.data(), guideVectorOrig.data(),
                                guideVectorDetected.data()};
  GUIDE_VECTORS newGuideVectors = {newGuideVectorDiff.data(),
                                   newGuideVectorOrig.data(),
                                   newGuideVectorDetected.data()};

  detection(quotaBuffer, diffVec, 4, harmVec, freqBandTable, sfmOrig, sfmSbr,
            guideVectors, newGuideVectors, paramsAac.thresHolds);

  EXPECT_EQ(harmVec[0], 1);
  EXPECT_EQ(harmVec[1], 1);
  EXPECT_EQ(harmVec[2], 1);
  EXPECT_GT(newGuideVectorDiff[0], FIXP_DBL(0));
  EXPECT_EQ(guideVectorOrig[1], paramsAac.thresHolds.thresHoldToneGuide);
  EXPECT_GT(newGuideVectorOrig[1], FIXP_DBL(0));
  EXPECT_GT(newGuideVectorOrig[2], FIXP_DBL(0));
}

}  // namespace
