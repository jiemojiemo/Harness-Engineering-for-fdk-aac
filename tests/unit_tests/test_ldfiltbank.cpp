#include <algorithm>
#include <vector>

#include <gtest/gtest.h>

#include "ldfiltbank.h"

namespace {

bool AllZero(const std::vector<PCM_DEC> &values) {
  return std::all_of(values.begin(), values.end(),
                     [](PCM_DEC value) { return value == 0; });
}

template <typename T>
bool AnyNonZero(const std::vector<T> &values) {
  return std::any_of(values.begin(), values.end(),
                     [](T value) { return value != static_cast<T>(0); });
}

}  // namespace

TEST(InvMdctTransformLowDelayTest, ProducesSilenceForZeroInputAcrossLengths) {
  const int lengths[] = {256, 240, 160, 128, 120, 512, 480};

  for (int length : lengths) {
    std::vector<FIXP_DBL> mdctData(length, (FIXP_DBL)0);
    std::vector<FIXP_DBL> filterState(length * 3 / 2, (FIXP_DBL)0);
    std::vector<PCM_DEC> output(length, 0);

    const int result = InvMdctTransformLowDelay_fdk(
        mdctData.data(), 0, output.data(), filterState.data(), length);

    EXPECT_EQ(result, 1);
    EXPECT_TRUE(AllZero(output));
    EXPECT_FALSE(AnyNonZero(filterState));
  }
}

TEST(InvMdctTransformLowDelayTest, ProducesSamplesForImpulseAcrossGainPaths) {
  const int lengths[] = {256, 240, 128, 480};

  for (int length : lengths) {
    std::vector<FIXP_DBL> mdctData(length, (FIXP_DBL)0);
    std::vector<FIXP_DBL> originalData(length, (FIXP_DBL)0);
    std::vector<FIXP_DBL> filterState(length * 3 / 2, (FIXP_DBL)0);
    std::vector<PCM_DEC> output(length, 0);
    mdctData[length / 3] = (FIXP_DBL)(1 << 26);
    mdctData[length / 2] = -((FIXP_DBL)1 << 25);
    originalData = mdctData;

    const int result = InvMdctTransformLowDelay_fdk(
        mdctData.data(), 0, output.data(), filterState.data(), length);

    EXPECT_EQ(result, 1);
    EXPECT_NE(mdctData, originalData);
    EXPECT_TRUE(AnyNonZero(filterState));
  }
}

TEST(InvMdctTransformLowDelayTest,
     ProducesSilenceForThreeQuarterRadix2DefaultWindowSelection) {
  constexpr int kLength = 384;
  std::vector<FIXP_DBL> mdctData(kLength, (FIXP_DBL)0);
  std::vector<FIXP_DBL> filterState(kLength * 3 / 2, (FIXP_DBL)0);
  std::vector<PCM_DEC> output(kLength, 0);

  const int result = InvMdctTransformLowDelay_fdk(
      mdctData.data(), 0, output.data(), filterState.data(), kLength);

  EXPECT_EQ(result, 1);
  EXPECT_TRUE(AllZero(output));
  EXPECT_FALSE(AnyNonZero(filterState));
}
