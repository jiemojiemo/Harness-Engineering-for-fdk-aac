#include <array>

#include <gtest/gtest.h>

#include "usacdec_ace_ltp.h"

TEST(PredLt4Test, LeavesZeroExcitationSilentForWrappedFraction) {
  std::array<FIXP_DBL, 160> excitation = {};
  FIXP_DBL *subframe = excitation.data() + 64;

  Pred_lt4(subframe, 20, 0);

  for (int i = 0; i < 65; i++) {
    EXPECT_EQ(subframe[i], 0);
  }
}

TEST(PredLt4Test, LeavesZeroExcitationSilentForShiftedFraction) {
  std::array<FIXP_DBL, 160> excitation = {};
  FIXP_DBL *subframe = excitation.data() + 64;

  Pred_lt4(subframe, 20, 1);

  for (int i = 0; i < 65; i++) {
    EXPECT_EQ(subframe[i], 0);
  }
}

TEST(PredLt4PostfilterTest, LeavesZeroExcitationSilent) {
  std::array<FIXP_DBL, 160> excitation = {};
  FIXP_DBL *subframe = excitation.data() + 64;

  Pred_lt4_postfilter(subframe);

  for (int i = 0; i < 64; i++) {
    EXPECT_EQ(subframe[i], 0);
  }
}
