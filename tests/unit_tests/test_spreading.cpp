#include <gtest/gtest.h>

#include "spreading.h"

TEST(FDKaacEncSpreadingMaxTest, PropagatesEnergyTowardHigherFrequencies) {
  const FIXP_DBL half = FL2FXCONST_DBL(0.5);
  const FIXP_DBL zero = FL2FXCONST_DBL(0.0);
  const FIXP_DBL lowFactors[] = {zero, zero, zero, zero};
  const FIXP_DBL highFactors[] = {zero, half, half, half};
  const FIXP_DBL first = FL2FXCONST_DBL(0.8);
  const FIXP_DBL third = FL2FXCONST_DBL(0.7);
  FIXP_DBL energy[] = {first, FL2FXCONST_DBL(0.1), third,
                       FL2FXCONST_DBL(0.1)};

  FDKaacEnc_SpreadingMax(4, lowFactors, highFactors, energy);

  EXPECT_EQ(energy[0], first);
  EXPECT_EQ(energy[1], fMult(half, first));
  EXPECT_EQ(energy[2], third);
  EXPECT_EQ(energy[3], fMult(half, third));
}

TEST(FDKaacEncSpreadingMaxTest, PropagatesEnergyTowardLowerFrequencies) {
  const FIXP_DBL half = FL2FXCONST_DBL(0.5);
  const FIXP_DBL zero = FL2FXCONST_DBL(0.0);
  const FIXP_DBL lowFactors[] = {half, half, half, zero};
  const FIXP_DBL highFactors[] = {zero, zero, zero, zero};
  const FIXP_DBL last = FL2FXCONST_DBL(0.8);
  const FIXP_DBL third = fMult(half, last);
  const FIXP_DBL second = fMult(half, third);
  FIXP_DBL energy[] = {FL2FXCONST_DBL(0.05), FL2FXCONST_DBL(0.1),
                       FL2FXCONST_DBL(0.1), last};

  FDKaacEnc_SpreadingMax(4, lowFactors, highFactors, energy);

  EXPECT_EQ(energy[0], fMult(half, second));
  EXPECT_EQ(energy[1], second);
  EXPECT_EQ(energy[2], third);
  EXPECT_EQ(energy[3], last);
}
