#include <gtest/gtest.h>

#include "chaosmeasure.h"

TEST(FDKaacEncCalculateChaosMeasureTest,
     FlatSpectrumProducesMaximumChaosForInteriorLines) {
  FIXP_DBL mdctData[] = {100, 100, 100, 100, 100, 100, 100, 100};
  FIXP_DBL chaosMeasure[] = {0, 0, 0, 0, 0, 0, 0, 0};

  FDKaacEnc_CalculateChaosMeasure(mdctData, 8, chaosMeasure);

  EXPECT_EQ(chaosMeasure[0], (FIXP_DBL)MAXVAL_DBL);
  EXPECT_EQ(chaosMeasure[1], (FIXP_DBL)MAXVAL_DBL);
  EXPECT_EQ(chaosMeasure[2], (FIXP_DBL)MAXVAL_DBL);
  EXPECT_EQ(chaosMeasure[3], (FIXP_DBL)MAXVAL_DBL);
  EXPECT_EQ(chaosMeasure[4], (FIXP_DBL)MAXVAL_DBL);
}

TEST(FDKaacEncCalculateChaosMeasureTest,
     IsolatedPeakProducesLowChaosAtPeakLines) {
  FIXP_DBL mdctData[] = {0, 0, 1000, 1000, 0, 0, 0, 0};
  FIXP_DBL chaosMeasure[] = {MAXVAL_DBL, MAXVAL_DBL, MAXVAL_DBL, MAXVAL_DBL,
                             MAXVAL_DBL, MAXVAL_DBL, MAXVAL_DBL, MAXVAL_DBL};

  FDKaacEnc_CalculateChaosMeasure(mdctData, 8, chaosMeasure);

  EXPECT_EQ(chaosMeasure[0], 0);
  EXPECT_EQ(chaosMeasure[1], 0);
  EXPECT_EQ(chaosMeasure[2], 0);
  EXPECT_EQ(chaosMeasure[3], 0);
  EXPECT_EQ(chaosMeasure[4], (FIXP_DBL)MAXVAL_DBL);
  EXPECT_EQ(chaosMeasure[5], FL2FXCONST_DBL(0.5));
  EXPECT_EQ(chaosMeasure[6], FL2FXCONST_DBL(0.5));
  EXPECT_EQ(chaosMeasure[7], FL2FXCONST_DBL(0.5));
}
