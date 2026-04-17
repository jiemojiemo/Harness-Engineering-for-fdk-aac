// Unit tests for libSBRdec/src/sbrdec_drc.cpp

#include <gtest/gtest.h>

#define sbrDecoder_drcInitChannel sbrDecoder_drcInitChannel_for_test
#define sbrDecoder_drcUpdateChannel sbrDecoder_drcUpdateChannel_for_test
#define sbrDecoder_drcApplySlot sbrDecoder_drcApplySlot_for_test
#define sbrDecoder_drcApply sbrDecoder_drcApply_for_test
#include "libSBRdec/src/sbrdec_drc.cpp"
#undef sbrDecoder_drcInitChannel
#undef sbrDecoder_drcUpdateChannel
#undef sbrDecoder_drcApplySlot
#undef sbrDecoder_drcApply

class SbrDecDrcTest : public ::testing::Test {
protected:
  SBRDEC_DRC_CHANNEL drcData;
  HANDLE_SBR_DRC_CHANNEL hDrcData;

  void SetUp() override {
    hDrcData = &drcData;
    FDKmemclear(&drcData, sizeof(SBRDEC_DRC_CHANNEL));
  }
};

// Test sbrDecoder_drcInitChannel with NULL handle
TEST_F(SbrDecDrcTest, InitChannelNullHandle) {
  sbrDecoder_drcInitChannel_for_test(NULL);
  // Should return without crash
}

// Test sbrDecoder_drcInitChannel with valid handle
TEST_F(SbrDecDrcTest, InitChannelValid) {
  sbrDecoder_drcInitChannel_for_test(hDrcData);

  // Verify initialization
  EXPECT_EQ(hDrcData->prevFact_exp, 1);
  EXPECT_EQ(hDrcData->currFact_exp, 1);
  EXPECT_EQ(hDrcData->nextFact_exp, 1);
  EXPECT_EQ(hDrcData->numBandsCurr, 1);
  EXPECT_EQ(hDrcData->numBandsNext, 1);
  EXPECT_EQ(hDrcData->winSequenceCurr, 0);
  EXPECT_EQ(hDrcData->winSequenceNext, 0);
  EXPECT_EQ(hDrcData->drcInterpolationSchemeCurr, 0);
  EXPECT_EQ(hDrcData->drcInterpolationSchemeNext, 0);
  EXPECT_EQ(hDrcData->enable, 0);

  // Check prevFact_mag initialization
  for (int i = 0; i < 64; i++) {
    EXPECT_EQ(hDrcData->prevFact_mag[i], FL2FXCONST_DBL(0.5f));
  }

  // Check currFact_mag and nextFact_mag initialization
  for (int i = 0; i < SBRDEC_MAX_DRC_BANDS; i++) {
    EXPECT_EQ(hDrcData->currFact_mag[i], FL2FXCONST_DBL(0.5f));
    EXPECT_EQ(hDrcData->nextFact_mag[i], FL2FXCONST_DBL(0.5f));
  }
}

// Test sbrDecoder_drcUpdateChannel with NULL handle
TEST_F(SbrDecDrcTest, UpdateChannelNullHandle) {
  sbrDecoder_drcUpdateChannel_for_test(NULL);
  // Should return without crash
}

// Test sbrDecoder_drcUpdateChannel with disabled DRC
TEST_F(SbrDecDrcTest, UpdateChannelDisabled) {
  sbrDecoder_drcInitChannel_for_test(hDrcData);
  hDrcData->enable = 0;

  sbrDecoder_drcUpdateChannel_for_test(hDrcData);
  // Should return without crash
}

// Test sbrDecoder_drcUpdateChannel with enabled DRC
TEST_F(SbrDecDrcTest, UpdateChannelEnabled) {
  sbrDecoder_drcInitChannel_for_test(hDrcData);
  hDrcData->enable = 1;

  // Set up next values
  hDrcData->nextFact_exp = 2;
  hDrcData->numBandsNext = 3;
  hDrcData->drcInterpolationSchemeNext = 5;
  hDrcData->winSequenceNext = 1;

  for (int i = 0; i < SBRDEC_MAX_DRC_BANDS; i++) {
    hDrcData->nextFact_mag[i] = FL2FXCONST_DBL(0.7f);
    hDrcData->bandTopNext[i] = i + 10;
  }

  sbrDecoder_drcUpdateChannel_for_test(hDrcData);

  // Verify swap
  EXPECT_EQ(hDrcData->currFact_exp, 2);
  EXPECT_EQ(hDrcData->numBandsCurr, 3);
  EXPECT_EQ(hDrcData->drcInterpolationSchemeCurr, 5);
  EXPECT_EQ(hDrcData->winSequenceCurr, 1);

  for (int i = 0; i < SBRDEC_MAX_DRC_BANDS; i++) {
    EXPECT_EQ(hDrcData->currFact_mag[i], FL2FXCONST_DBL(0.7f));
    EXPECT_EQ(hDrcData->bandTopCurr[i], i + 10);
  }
}

// Test sbrDecoder_drcApplySlot with NULL handle
TEST_F(SbrDecDrcTest, ApplySlotNullHandle) {
  FIXP_DBL qmfReal[64] = {0};
  FIXP_DBL qmfImag[64] = {0};

  sbrDecoder_drcApplySlot_for_test(NULL, qmfReal, qmfImag, 0, 32, 2);
  // Should return without crash
}

// Test sbrDecoder_drcApplySlot with disabled DRC
TEST_F(SbrDecDrcTest, ApplySlotDisabled) {
  sbrDecoder_drcInitChannel_for_test(hDrcData);
  hDrcData->enable = 0;

  FIXP_DBL qmfReal[64] = {0};
  FIXP_DBL qmfImag[64] = {0};

  sbrDecoder_drcApplySlot_for_test(hDrcData, qmfReal, qmfImag, 0, 32, 2);
  // Should return without crash
}

// Test sbrDecoder_drcApplySlot with enabled DRC - first half long window
TEST_F(SbrDecDrcTest, ApplySlotEnabledFirstHalfLongWindow) {
  sbrDecoder_drcInitChannel_for_test(hDrcData);
  hDrcData->enable = 1;
  hDrcData->winSequenceCurr = 0; // long window
  hDrcData->numBandsCurr = 2;
  hDrcData->bandTopCurr[0] = 10;
  hDrcData->bandTopCurr[1] = 20;
  hDrcData->currFact_exp = 1;
  hDrcData->prevFact_exp = 1;
  hDrcData->drcInterpolationSchemeCurr = 0;

  FIXP_DBL qmfReal[64];
  FIXP_DBL qmfImag[64];
  for (int i = 0; i < 64; i++) {
    qmfReal[i] = FL2FXCONST_DBL(0.5f);
    qmfImag[i] = FL2FXCONST_DBL(0.5f);
  }

  sbrDecoder_drcApplySlot_for_test(hDrcData, qmfReal, qmfImag, 0, 32, 2);
  // Should apply DRC without crash
}

// Test sbrDecoder_drcApplySlot with enabled DRC - second half long window
TEST_F(SbrDecDrcTest, ApplySlotEnabledSecondHalfLongWindow) {
  sbrDecoder_drcInitChannel_for_test(hDrcData);
  hDrcData->enable = 1;
  hDrcData->winSequenceNext = 0; // long window
  hDrcData->numBandsNext = 2;
  hDrcData->bandTopNext[0] = 10;
  hDrcData->bandTopNext[1] = 20;
  hDrcData->nextFact_exp = 1;
  hDrcData->prevFact_exp = 1;
  hDrcData->drcInterpolationSchemeNext = 0;

  FIXP_DBL qmfReal[64];
  FIXP_DBL qmfImag[64];
  for (int i = 0; i < 64; i++) {
    qmfReal[i] = FL2FXCONST_DBL(0.5f);
    qmfImag[i] = FL2FXCONST_DBL(0.5f);
  }

  sbrDecoder_drcApplySlot_for_test(hDrcData, qmfReal, qmfImag, 20, 32, 2);
  // Should apply DRC without crash
}

// Test sbrDecoder_drcApplySlot with short windows
TEST_F(SbrDecDrcTest, ApplySlotEnabledShortWindow) {
  sbrDecoder_drcInitChannel_for_test(hDrcData);
  hDrcData->enable = 1;
  hDrcData->winSequenceCurr = 2; // short window
  hDrcData->numBandsCurr = 2;
  hDrcData->bandTopCurr[0] = 10;
  hDrcData->bandTopCurr[1] = 20;
  hDrcData->currFact_exp = 1;
  hDrcData->prevFact_exp = 1;

  FIXP_DBL qmfReal[64];
  FIXP_DBL qmfImag[64];
  for (int i = 0; i < 64; i++) {
    qmfReal[i] = FL2FXCONST_DBL(0.5f);
    qmfImag[i] = FL2FXCONST_DBL(0.5f);
  }

  sbrDecoder_drcApplySlot_for_test(hDrcData, qmfReal, qmfImag, 5, 32, 2);
  // Should apply DRC without crash
}

// Test sbrDecoder_drcApplySlot with LP mode
TEST_F(SbrDecDrcTest, ApplySlotLPMode) {
  sbrDecoder_drcInitChannel_for_test(hDrcData);
  hDrcData->enable = 1;
  hDrcData->winSequenceCurr = 0;
  hDrcData->numBandsCurr = 1;
  hDrcData->bandTopCurr[0] = 15;
  hDrcData->currFact_exp = 1;
  hDrcData->prevFact_exp = 1;

  FIXP_DBL qmfReal[64];
  for (int i = 0; i < 64; i++) {
    qmfReal[i] = FL2FXCONST_DBL(0.5f);
  }

  sbrDecoder_drcApplySlot_for_test(hDrcData, qmfReal, NULL, 0, 32, 2);
  // Should apply DRC in LP mode without crash
}

// Test sbrDecoder_drcApplySlot with 960 framing
TEST_F(SbrDecDrcTest, ApplySlot960Framing) {
  sbrDecoder_drcInitChannel_for_test(hDrcData);
  hDrcData->enable = 1;
  hDrcData->winSequenceCurr = 0;
  hDrcData->numBandsCurr = 1;
  hDrcData->bandTopCurr[0] = 15;
  hDrcData->currFact_exp = 1;
  hDrcData->prevFact_exp = 1;

  FIXP_DBL qmfReal[64];
  FIXP_DBL qmfImag[64];
  for (int i = 0; i < 64; i++) {
    qmfReal[i] = FL2FXCONST_DBL(0.5f);
    qmfImag[i] = FL2FXCONST_DBL(0.5f);
  }

  sbrDecoder_drcApplySlot_for_test(hDrcData, qmfReal, qmfImag, 0, 30, 2);
  // Should apply DRC with 960 framing without crash
}

// Test sbrDecoder_drcApplySlot with interpolation scheme
TEST_F(SbrDecDrcTest, ApplySlotInterpolationScheme) {
  sbrDecoder_drcInitChannel_for_test(hDrcData);
  hDrcData->enable = 1;
  hDrcData->winSequenceCurr = 0;
  hDrcData->numBandsCurr = 1;
  hDrcData->bandTopCurr[0] = 15;
  hDrcData->currFact_exp = 1;
  hDrcData->prevFact_exp = 1;
  hDrcData->drcInterpolationSchemeCurr = 5;

  FIXP_DBL qmfReal[64];
  FIXP_DBL qmfImag[64];
  for (int i = 0; i < 64; i++) {
    qmfReal[i] = FL2FXCONST_DBL(0.5f);
    qmfImag[i] = FL2FXCONST_DBL(0.5f);
  }

  sbrDecoder_drcApplySlot_for_test(hDrcData, qmfReal, qmfImag, 0, 32, 2);
  // Should apply DRC with interpolation scheme without crash
}

// Test sbrDecoder_drcApplySlot transition from long to short
TEST_F(SbrDecDrcTest, ApplySlotLongToShortTransition) {
  sbrDecoder_drcInitChannel_for_test(hDrcData);
  hDrcData->enable = 1;
  hDrcData->winSequenceCurr = 0; // long
  hDrcData->winSequenceNext = 2; // short
  hDrcData->numBandsNext = 1;
  hDrcData->bandTopNext[0] = 15;
  hDrcData->nextFact_exp = 1;
  hDrcData->prevFact_exp = 1;

  FIXP_DBL qmfReal[64];
  FIXP_DBL qmfImag[64];
  for (int i = 0; i < 64; i++) {
    qmfReal[i] = FL2FXCONST_DBL(0.5f);
    qmfImag[i] = FL2FXCONST_DBL(0.5f);
  }

  sbrDecoder_drcApplySlot_for_test(hDrcData, qmfReal, qmfImag, 20, 32, 2);
  // Should handle transition without crash
}

// Test sbrDecoder_drcApplySlot with multiple bands
TEST_F(SbrDecDrcTest, ApplySlotMultipleBands) {
  sbrDecoder_drcInitChannel_for_test(hDrcData);
  hDrcData->enable = 1;
  hDrcData->winSequenceCurr = 0;
  hDrcData->numBandsCurr = 4;
  hDrcData->bandTopCurr[0] = 5;
  hDrcData->bandTopCurr[1] = 10;
  hDrcData->bandTopCurr[2] = 15;
  hDrcData->bandTopCurr[3] = 20;
  hDrcData->currFact_exp = 1;
  hDrcData->prevFact_exp = 1;

  FIXP_DBL qmfReal[64];
  FIXP_DBL qmfImag[64];
  for (int i = 0; i < 64; i++) {
    qmfReal[i] = FL2FXCONST_DBL(0.5f);
    qmfImag[i] = FL2FXCONST_DBL(0.5f);
  }

  sbrDecoder_drcApplySlot_for_test(hDrcData, qmfReal, qmfImag, 0, 32, 2);
  // Should apply DRC to multiple bands without crash
}

// Test sbrDecoder_drcApply with NULL handle
TEST_F(SbrDecDrcTest, ApplyNullHandle) {
  FIXP_DBL *qmfReal[32];
  FIXP_DBL *qmfImag[32];
  FIXP_DBL bufferReal[32][64];
  FIXP_DBL bufferImag[32][64];

  for (int i = 0; i < 32; i++) {
    qmfReal[i] = bufferReal[i];
    qmfImag[i] = bufferImag[i];
    FDKmemclear(bufferReal[i], 64 * sizeof(FIXP_DBL));
    FDKmemclear(bufferImag[i], 64 * sizeof(FIXP_DBL));
  }

  int scaleFactor = 0;
  sbrDecoder_drcApply_for_test(NULL, qmfReal, qmfImag, 32, &scaleFactor);
  // Should return without crash
}

// Test sbrDecoder_drcApply with disabled DRC
TEST_F(SbrDecDrcTest, ApplyDisabled) {
  sbrDecoder_drcInitChannel_for_test(hDrcData);
  hDrcData->enable = 0;

  FIXP_DBL *qmfReal[32];
  FIXP_DBL *qmfImag[32];
  FIXP_DBL bufferReal[32][64];
  FIXP_DBL bufferImag[32][64];

  for (int i = 0; i < 32; i++) {
    qmfReal[i] = bufferReal[i];
    qmfImag[i] = bufferImag[i];
    FDKmemclear(bufferReal[i], 64 * sizeof(FIXP_DBL));
    FDKmemclear(bufferImag[i], 64 * sizeof(FIXP_DBL));
  }

  int scaleFactor = 0;
  sbrDecoder_drcApply_for_test(hDrcData, qmfReal, qmfImag, 32, &scaleFactor);

  // Scale factor should not change when disabled
  EXPECT_EQ(scaleFactor, 0);
}

// Test sbrDecoder_drcApply with enabled DRC
TEST_F(SbrDecDrcTest, ApplyEnabled) {
  sbrDecoder_drcInitChannel_for_test(hDrcData);
  hDrcData->enable = 1;
  hDrcData->prevFact_exp = 2;
  hDrcData->currFact_exp = 3;
  hDrcData->nextFact_exp = 1;

  FIXP_DBL *qmfReal[32];
  FIXP_DBL *qmfImag[32];
  FIXP_DBL bufferReal[32][64];
  FIXP_DBL bufferImag[32][64];

  for (int i = 0; i < 32; i++) {
    qmfReal[i] = bufferReal[i];
    qmfImag[i] = bufferImag[i];
    FDKmemclear(bufferReal[i], 64 * sizeof(FIXP_DBL));
    FDKmemclear(bufferImag[i], 64 * sizeof(FIXP_DBL));
  }

  int scaleFactor = 0;
  sbrDecoder_drcApply_for_test(hDrcData, qmfReal, qmfImag, 32, &scaleFactor);

  // Scale factor should be updated to max exp
  EXPECT_EQ(scaleFactor, 3);
}

// Test sbrDecoder_drcApply with LP mode (no imaginary buffer)
TEST_F(SbrDecDrcTest, ApplyLPMode) {
  sbrDecoder_drcInitChannel_for_test(hDrcData);
  hDrcData->enable = 1;

  FIXP_DBL *qmfReal[32];
  FIXP_DBL bufferReal[32][64];

  for (int i = 0; i < 32; i++) {
    qmfReal[i] = bufferReal[i];
    FDKmemclear(bufferReal[i], 64 * sizeof(FIXP_DBL));
  }

  int scaleFactor = 0;
  sbrDecoder_drcApply_for_test(hDrcData, qmfReal, NULL, 32, &scaleFactor);

  // Should handle LP mode without crash
  EXPECT_EQ(scaleFactor, 1);
}
