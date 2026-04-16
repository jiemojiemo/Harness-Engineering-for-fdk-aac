#include <gtest/gtest.h>

#include "sac_qmf.h"

TEST(CalculateSpaceSynthesisQmfTest, ReturnsInvalidHandleForNullDomain) {
  SACDEC_ERROR error =
      CalculateSpaceSynthesisQmf(nullptr, nullptr, nullptr, 1, nullptr);

  EXPECT_EQ(error, MPS_INVALID_HANDLE);
}

TEST(CalculateSpaceAnalysisQmfTest, ReturnsInvalidHandleForNullFilterbank) {
  SACDEC_ERROR error =
      CalculateSpaceAnalysisQmf(nullptr, nullptr, nullptr, nullptr);

  EXPECT_EQ(error, MPS_INVALID_HANDLE);
}
