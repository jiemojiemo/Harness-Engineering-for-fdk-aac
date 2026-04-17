#include <array>

#include <gtest/gtest.h>

#define mapSineFlagsPvc mapSineFlagsPvc_for_test
#define aliasingReduction aliasingReduction_for_test
#define calculateSbrEnvelope calculateSbrEnvelope_for_test
#define createSbrEnvelopeCalc createSbrEnvelopeCalc_for_test
#define deleteSbrEnvelopeCalc deleteSbrEnvelopeCalc_for_test
#define resetSbrEnvelopeCalc resetSbrEnvelopeCalc_for_test
#define rescaleSubbandSamples rescaleSubbandSamples_for_test
#define maxSubbandSample maxSubbandSample_for_test
#define ResetLimiterBands ResetLimiterBands_for_test
#include "../../libSBRdec/src/env_calc.cpp"
#undef mapSineFlagsPvc
#undef aliasingReduction
#undef calculateSbrEnvelope
#undef createSbrEnvelopeCalc
#undef deleteSbrEnvelopeCalc
#undef resetSbrEnvelopeCalc
#undef rescaleSubbandSamples
#undef maxSubbandSample
#undef ResetLimiterBands

namespace {

TEST(EnvCalcMapSineFlagsTest, MapsNewAndContinuingSinesToQmfBands) {
  UCHAR freqBandTable[] = {10, 14, 18};
  ULONG addHarmonics[ADD_HARMONICS_FLAGS_SIZE] = {0xC0000000UL, 0};
  ULONG harmFlagsPrev[ADD_HARMONICS_FLAGS_SIZE] = {1UL << 16, 0};
  ULONG harmFlagsPrevActive[ADD_HARMONICS_FLAGS_SIZE] = {0xFFFFFFFFUL,
                                                         0xFFFFFFFFUL};
  std::array<SCHAR, MAX_FREQ_COEFFS> sineMapped = {};

  mapSineFlags(freqBandTable, 2, addHarmonics, harmFlagsPrev,
               harmFlagsPrevActive, 5, sineMapped.data());

  EXPECT_EQ(sineMapped[2], 5);
  EXPECT_EQ(sineMapped[6], 0);
  EXPECT_EQ(sineMapped[0], 32);
  EXPECT_EQ(harmFlagsPrev[0], (1UL << 12) | (1UL << 16));
  EXPECT_EQ(harmFlagsPrevActive[0], (1UL << 12) | (1UL << 16));
  EXPECT_EQ(harmFlagsPrevActive[1], 0u);
}

TEST(EnvCalcMapSineFlagsTest, LeavesPreviousActiveFlagsClearWhenTransientStartsLater) {
  UCHAR freqBandTable[] = {4, 8};
  ULONG addHarmonics[ADD_HARMONICS_FLAGS_SIZE] = {0x80000000UL, 0};
  ULONG harmFlagsPrev[ADD_HARMONICS_FLAGS_SIZE] = {0, 0};
  ULONG harmFlagsPrevActive[ADD_HARMONICS_FLAGS_SIZE] = {0xFFFFFFFFUL,
                                                         0xFFFFFFFFUL};
  std::array<SCHAR, MAX_FREQ_COEFFS> sineMapped = {};

  mapSineFlags(freqBandTable, 1, addHarmonics, harmFlagsPrev,
               harmFlagsPrevActive, PVC_NTIMESLOT, sineMapped.data());

  EXPECT_EQ(sineMapped[2], PVC_NTIMESLOT);
  EXPECT_EQ(harmFlagsPrev[0], (1UL << 6));
  EXPECT_EQ(harmFlagsPrevActive[0], 0u);
  EXPECT_EQ(harmFlagsPrevActive[1], 0u);
}

TEST(EnvCalcMapSineFlagsPvcTest, RestoresPreviousActiveSinesWhenSbrFrameTrails) {
  UCHAR freqBandTable[] = {10, 14, 18};
  ULONG harmFlagsPrev[ADD_HARMONICS_FLAGS_SIZE] = {(1UL << 12) | (1UL << 16), 0};
  ULONG harmFlagsPrevActive[ADD_HARMONICS_FLAGS_SIZE] = {1UL << 12, 0};
  std::array<SCHAR, MAX_FREQ_COEFFS> sineMapped = {};
  SCHAR sinusoidalPosPrev = PVC_NTIMESLOT + 3;

  mapSineFlagsPvc_for_test(freqBandTable, 2, harmFlagsPrev,
                           harmFlagsPrevActive, sineMapped.data(), 7,
                           &sinusoidalPosPrev, 1);

  EXPECT_EQ(sineMapped[2], 0);
  EXPECT_EQ(sineMapped[6], 3);
  EXPECT_EQ(sinusoidalPosPrev, 7);
}

TEST(EnvCalcMapSineFlagsPvcTest, ClearsMappingWhenFrameIsNotTrailing) {
  UCHAR freqBandTable[] = {10, 14, 18};
  ULONG harmFlagsPrev[ADD_HARMONICS_FLAGS_SIZE] = {(1UL << 12) | (1UL << 16), 0};
  ULONG harmFlagsPrevActive[ADD_HARMONICS_FLAGS_SIZE] = {1UL << 12, 0};
  std::array<SCHAR, MAX_FREQ_COEFFS> sineMapped = {};
  SCHAR sinusoidalPosPrev = 2;

  mapSineFlagsPvc_for_test(freqBandTable, 2, harmFlagsPrev,
                           harmFlagsPrevActive, sineMapped.data(), 9,
                           &sinusoidalPosPrev, 0);

  EXPECT_EQ(sineMapped[2], 32);
  EXPECT_EQ(sineMapped[6], 32);
  EXPECT_EQ(sinusoidalPosPrev, 9);
}

}  // namespace
