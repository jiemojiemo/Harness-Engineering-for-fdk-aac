#include <array>

#include <gtest/gtest.h>

#define FDKaacEnc_QCOutNew FDKaacEnc_QCOutNew_for_test
#define FDKaacEnc_QCOutInit FDKaacEnc_QCOutInit_for_test
#define FDKaacEnc_QCNew FDKaacEnc_QCNew_for_test
#define FDKaacEnc_QCInit FDKaacEnc_QCInit_for_test
#define FDKaacEnc_QCMainPrepare FDKaacEnc_QCMainPrepare_for_test
#define FDKaacEnc_QCMain FDKaacEnc_QCMain_for_test
#define FDKaacEnc_updateFillBits FDKaacEnc_updateFillBits_for_test
#define FDKaacEnc_updateBitres FDKaacEnc_updateBitres_for_test
#define FDKaacEnc_FinalizeBitConsumption \
  FDKaacEnc_FinalizeBitConsumption_for_test
#define FDKaacEnc_AdjustBitrate FDKaacEnc_AdjustBitrate_for_test
#define FDKaacEnc_QCClose FDKaacEnc_QCClose_for_test
#include "../../libAACenc/src/qc_main.cpp"
#undef FDKaacEnc_QCOutNew
#undef FDKaacEnc_QCOutInit
#undef FDKaacEnc_QCNew
#undef FDKaacEnc_QCInit
#undef FDKaacEnc_QCMainPrepare
#undef FDKaacEnc_QCMain
#undef FDKaacEnc_updateFillBits
#undef FDKaacEnc_updateBitres
#undef FDKaacEnc_FinalizeBitConsumption
#undef FDKaacEnc_AdjustBitrate
#undef FDKaacEnc_QCClose

TEST(QcMainBitrateModeTest, DetectsConstantBitrateModes) {
  EXPECT_EQ(isConstantBitrateMode(QCDATA_BR_MODE_CBR), 1);
  EXPECT_EQ(isConstantBitrateMode(QCDATA_BR_MODE_SFR), 1);
  EXPECT_EQ(isConstantBitrateMode(QCDATA_BR_MODE_FF), 1);
}

TEST(QcMainBitrateModeTest, RejectsVariableBitrateModes) {
  EXPECT_EQ(isConstantBitrateMode(QCDATA_BR_MODE_VBR_3), 0);
}

TEST(QcMainFrameLengthTest, CalculatesIntegerFrameLengthBytes) {
  EXPECT_EQ(FDKaacEnc_calcFrameLen(64000, 48000, 1024, FRAME_LEN_BYTES_INT),
            170);
}

TEST(QcMainFrameLengthTest, CalculatesModuloFrameLengthBytes) {
  EXPECT_EQ(FDKaacEnc_calcFrameLen(64000, 48000, 1024, FRAME_LEN_BYTES_MODULO),
            32000);
}

TEST(QcMainFrameLengthTest, LeavesRawProductForUnknownMode) {
  EXPECT_EQ(FDKaacEnc_calcFrameLen(64000, 48000, 1024,
                                   static_cast<FRAME_LEN_RESULT_MODE>(99)),
            8192000);
}

TEST(QcMainFramePaddingTest, LeavesPaddingOffWhenRestStaysPositive) {
  INT paddingRest = 40000;

  EXPECT_EQ(FDKaacEnc_framePadding(64000, 48000, 1024, &paddingRest), 0);
  EXPECT_EQ(paddingRest, 8000);
}

TEST(QcMainFramePaddingTest, EnablesPaddingWhenRestCrossesZero) {
  INT paddingRest = 1000;

  EXPECT_EQ(FDKaacEnc_framePadding(64000, 48000, 1024, &paddingRest), 1);
  EXPECT_EQ(paddingRest, 17000);
}

TEST(QcMainSfbMaxValueTest, TracksMaximumMagnitudePerGroupedBand) {
  std::array<INT, 5> offsets = {0, 3, 5, 6, 8};
  std::array<SHORT, 8> quantSpectrum = {-2, 7, -3, 4, -9, 1, -6, 5};
  std::array<UINT, 4> maxValue = {};

  const INT maxValueAll =
      FDKaacEnc_calcMaxValueInSfb(4, 2, 2, offsets.data(),
                                  quantSpectrum.data(), maxValue.data());

  EXPECT_EQ(maxValueAll, 9);
  EXPECT_EQ(maxValue[0], 7U);
  EXPECT_EQ(maxValue[1], 9U);
  EXPECT_EQ(maxValue[2], 1U);
  EXPECT_EQ(maxValue[3], 6U);
}

TEST(QcMainUpdateFillBitsTest, VariableBitrateAddsAlignmentAndMinimumFrameFill) {
  CHANNEL_MAPPING mapping = {};
  QC_STATE qcKernel = {};
  QC_OUT frame = {};
  QC_OUT *frames[1] = {&frame};
  ELEMENT_BITS *elementBits[(8)] = {};
  qcKernel.bitrateMode = QCDATA_BR_MODE_VBR_3;
  qcKernel.minBitsPerFrame = 120;
  frame.staticBits = 10;
  frame.usedDynBits = 93;
  frame.grantedDynBits = 100;
  frame.elementExtBits = 2;
  frame.globalExtBits = 3;

  EXPECT_EQ(FDKaacEnc_updateFillBits_for_test(&mapping, &qcKernel, elementBits,
                                              frames),
            AAC_ENC_OK);

  EXPECT_EQ(frame.totFillBits, 15);
  EXPECT_EQ(frame.totalBits, 115);
}

TEST(QcMainUpdateFillBitsTest, ConstantBitrateUsesReservoirSpace) {
  CHANNEL_MAPPING mapping = {};
  QC_STATE qcKernel = {};
  QC_OUT frame = {};
  QC_OUT *frames[1] = {&frame};
  ELEMENT_BITS *elementBits[(8)] = {};
  qcKernel.bitrateMode = QCDATA_BR_MODE_CBR;
  qcKernel.bitResTotMax = 100;
  qcKernel.bitResTot = 80;
  frame.staticBits = 10;
  frame.usedDynBits = 80;
  frame.grantedDynBits = 112;
  frame.elementExtBits = 2;
  frame.globalExtBits = 3;

  EXPECT_EQ(FDKaacEnc_updateFillBits_for_test(&mapping, &qcKernel, elementBits,
                                              frames),
            AAC_ENC_OK);

  EXPECT_EQ(frame.totFillBits, 24);
  EXPECT_EQ(frame.totalBits, 119);
}

TEST(QcMainUpdateFillBitsTest, FixedFrameModeLeavesFillBitsUnchanged) {
  CHANNEL_MAPPING mapping = {};
  QC_STATE qcKernel = {};
  QC_OUT frame = {};
  QC_OUT *frames[1] = {&frame};
  ELEMENT_BITS *elementBits[(8)] = {};
  qcKernel.bitrateMode = QCDATA_BR_MODE_FF;
  frame.totFillBits = 11;
  frame.totalBits = 77;

  EXPECT_EQ(FDKaacEnc_updateFillBits_for_test(&mapping, &qcKernel, elementBits,
                                              frames),
            AAC_ENC_OK);

  EXPECT_EQ(frame.totFillBits, 11);
  EXPECT_EQ(frame.totalBits, 77);
}

TEST(QcMainUpdateBitresTest, VariableBitrateClampsReservoirToFrameMaximum) {
  CHANNEL_MAPPING mapping = {};
  QC_STATE qcKernel = {};
  QC_OUT frame = {};
  QC_OUT *frames[1] = {&frame};
  qcKernel.bitrateMode = QCDATA_BR_MODE_VBR_4;
  qcKernel.maxBitsPerFrame = 90;
  qcKernel.bitResTotMax = 120;

  FDKaacEnc_updateBitres_for_test(&mapping, &qcKernel, frames);

  EXPECT_EQ(qcKernel.bitResTot, 90);
}

TEST(QcMainUpdateBitresTest, ConstantBitrateAddsUnusedGrantedBits) {
  CHANNEL_MAPPING mapping = {};
  QC_STATE qcKernel = {};
  QC_OUT frame = {};
  QC_OUT *frames[1] = {&frame};
  qcKernel.bitrateMode = QCDATA_BR_MODE_CBR;
  qcKernel.bitResTot = 40;
  frame.grantedDynBits = 120;
  frame.usedDynBits = 91;
  frame.totFillBits = 16;
  frame.alignBits = 5;

  FDKaacEnc_updateBitres_for_test(&mapping, &qcKernel, frames);

  EXPECT_EQ(qcKernel.bitResTot, 48);
}
