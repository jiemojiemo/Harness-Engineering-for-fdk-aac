#include <gtest/gtest.h>

#include "pre_echo_control.h"
#include "psy_configuration.h"

TEST(FDKaacEncInitPreEchoControlTest,
     CopiesInitialThresholdsAndEnablesPreEchoCalculation) {
  FIXP_DBL previousThresholds[] = {0, 0, 0};
  FIXP_DBL initialThresholds[] = {10, 20, 30};
  INT calcPreEcho = 0;
  INT mdctScalenm1 = -1;

  FDKaacEnc_InitPreEchoControl(previousThresholds, &calcPreEcho, 3,
                               initialThresholds, &mdctScalenm1);

  EXPECT_EQ(previousThresholds[0], initialThresholds[0]);
  EXPECT_EQ(previousThresholds[1], initialThresholds[1]);
  EXPECT_EQ(previousThresholds[2], initialThresholds[2]);
  EXPECT_EQ(calcPreEcho, 1);
  EXPECT_EQ(mdctScalenm1, PCM_QUANT_THR_SCALE >> 1);
}

TEST(FDKaacEncPreEchoControlTest,
     CopiesCurrentThresholdsWhenCalculationIsDisabled) {
  FIXP_DBL previousThresholds[] = {1, 2};
  FIXP_DBL thresholds[] = {5, 6};
  INT mdctScalenm1 = 3;

  FDKaacEnc_PreEchoControl(previousThresholds, 0, 2, 4,
                           FL2FXCONST_SGL(0.5), thresholds, 7,
                           &mdctScalenm1);

  EXPECT_EQ(previousThresholds[0], 5);
  EXPECT_EQ(previousThresholds[1], 6);
  EXPECT_EQ(thresholds[0], 5);
  EXPECT_EQ(thresholds[1], 6);
  EXPECT_EQ(mdctScalenm1, 7);
}

TEST(FDKaacEncPreEchoControlTest,
     UsesPreviousThresholdsWhenCurrentMdctScaleIsLarger) {
  FIXP_DBL previousThresholds[] = {80, 80};
  FIXP_DBL thresholds[] = {200, 20};
  const FIXP_DBL originalFirstThreshold = thresholds[0];
  const FIXP_DBL originalSecondThreshold = thresholds[1];
  const FIXP_SGL minRemainingThresholdFactor = FL2FXCONST_SGL(0.5);
  INT mdctScalenm1 = 1;

  FDKaacEnc_PreEchoControl(previousThresholds, 1, 2, 4,
                           minRemainingThresholdFactor, thresholds, 2,
                           &mdctScalenm1);

  EXPECT_EQ(previousThresholds[0], originalFirstThreshold);
  EXPECT_EQ(previousThresholds[1], originalSecondThreshold);
  EXPECT_EQ(thresholds[0],
            fMult(minRemainingThresholdFactor, originalFirstThreshold));
  EXPECT_EQ(thresholds[1], originalSecondThreshold);
  EXPECT_EQ(mdctScalenm1, 2);
}

TEST(FDKaacEncPreEchoControlTest,
     LimitsThresholdsWhenPreviousMdctScaleIsLarger) {
  FIXP_DBL previousThresholds[] = {10, 10};
  FIXP_DBL thresholds[] = {200, 80};
  const FIXP_DBL originalFirstThreshold = thresholds[0];
  const FIXP_DBL originalSecondThreshold = thresholds[1];
  INT mdctScalenm1 = 2;

  FDKaacEnc_PreEchoControl(previousThresholds, 1, 2, 4,
                           FL2FXCONST_SGL(0.5), thresholds, 1,
                           &mdctScalenm1);

  EXPECT_EQ(previousThresholds[0], originalFirstThreshold);
  EXPECT_EQ(previousThresholds[1], originalSecondThreshold);
  EXPECT_EQ(thresholds[0], 160);
  EXPECT_EQ(thresholds[1], originalSecondThreshold);
  EXPECT_EQ(mdctScalenm1, 1);
}
