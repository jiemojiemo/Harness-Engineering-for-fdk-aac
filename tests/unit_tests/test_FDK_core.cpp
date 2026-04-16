#include <gtest/gtest.h>

#include "FDK_core.h"

TEST(FDKToolsGetLibInfoTest, ReturnsErrorForNullInfo) {
  EXPECT_EQ(FDK_toolsGetLibInfo(nullptr), -1);
}
