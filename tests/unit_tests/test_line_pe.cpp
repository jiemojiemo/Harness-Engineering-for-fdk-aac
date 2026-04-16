#include <gtest/gtest.h>

#include "line_pe.h"

namespace {

FIXP_DBL LdData(float value) {
  return FL2FXCONST_DBL(value / LD_DATA_SCALING);
}

}  // namespace

TEST(FDKaacEncPrepareSfbPeTest, CountsLinesOnlyWhenEnergyExceedsThreshold) {
  PE_CHANNEL_DATA pe = {};
  FIXP_DBL energy[MAX_GROUPED_SFB] = {};
  FIXP_DBL threshold[MAX_GROUPED_SFB] = {};
  FIXP_DBL formFactor[MAX_GROUPED_SFB] = {};
  INT offsets[MAX_GROUPED_SFB + 1] = {};

  for (int i = 0; i <= 4; ++i) {
    offsets[i] = i * 4;
  }
  energy[0] = LdData(4.0f);
  threshold[0] = LdData(1.0f);
  energy[1] = LdData(1.0f);
  threshold[1] = LdData(4.0f);
  energy[2] = LdData(2.0f);
  threshold[2] = LdData(1.0f);
  energy[3] = LdData(1.0f);
  threshold[3] = LdData(2.0f);

  FDKaacEnc_prepareSfbPe(&pe, energy, threshold, formFactor, offsets, 4, 2, 2);

  EXPECT_GT(pe.sfbNLines[0], 0);
  EXPECT_LE(pe.sfbNLines[0], 4);
  EXPECT_EQ(pe.sfbNLines[1], 0);
  EXPECT_GT(pe.sfbNLines[2], 0);
  EXPECT_LE(pe.sfbNLines[2], 4);
  EXPECT_EQ(pe.sfbNLines[3], 0);
}

TEST(FDKaacEncCalcSfbPeTest, CalculatesPeForActiveBandsAndZerosInactiveBands) {
  PE_CHANNEL_DATA pe = {};
  FIXP_DBL energy[MAX_GROUPED_SFB] = {};
  FIXP_DBL threshold[MAX_GROUPED_SFB] = {};
  INT isBook[MAX_GROUPED_SFB] = {};
  INT isScale[MAX_GROUPED_SFB] = {};

  pe.sfbNLines[0] = 1;
  pe.sfbNLines[1] = 2;
  pe.sfbNLines[2] = 3;
  pe.sfbNLines[3] = 4;
  energy[0] = LdData(4.0f);
  threshold[0] = 0;
  energy[1] = LdData(1.0f);
  threshold[1] = 0;
  energy[2] = 0;
  threshold[2] = LdData(1.0f);
  isBook[2] = 1;
  isScale[2] = 3;
  energy[3] = 0;
  threshold[3] = LdData(1.0f);

  FDKaacEnc_calcSfbPe(&pe, energy, threshold, 4, 2, 2, isBook, isScale);

  EXPECT_GT(pe.sfbPe[0], 0);
  EXPECT_GT(pe.sfbConstPart[0], 0);
  EXPECT_EQ(pe.sfbNActiveLines[0], 1);
  EXPECT_GT(pe.sfbPe[1], 0);
  EXPECT_GT(pe.sfbNActiveLines[1], 0);
  EXPECT_LT(pe.sfbNActiveLines[1], pe.sfbNLines[1]);
  EXPECT_EQ(pe.sfbPe[2], 0);
  EXPECT_EQ(pe.sfbConstPart[2], 0);
  EXPECT_EQ(pe.sfbNActiveLines[2], 0);
  EXPECT_EQ(pe.sfbPe[3], 0);
  EXPECT_EQ(pe.sfbConstPart[3], 0);
  EXPECT_EQ(pe.sfbNActiveLines[3], 0);
  EXPECT_GT(pe.pe, 0);
  EXPECT_GT(pe.constPart, 0);
  EXPECT_GT(pe.nActiveLines, 0);
}
