#include <gtest/gtest.h>

#include "resampler.h"

TEST(FDKaacEncInitDownsamplerTest, SelectsHighestBandwidthFilter) {
  DOWNSAMPLER downsampler = {};
  downsampler.downFilter.states[0][0] = 123;

  const INT result = FDKaacEnc_InitDownsampler(&downsampler, 480, 2);

  EXPECT_EQ(result, 1);
  EXPECT_EQ(downsampler.downFilter.Wc, 480);
  EXPECT_EQ(downsampler.downFilter.noCoeffs, 15);
  EXPECT_EQ(downsampler.delay, 4);
  EXPECT_EQ(downsampler.ratio, 2);
  EXPECT_EQ(downsampler.pending, 1);
  EXPECT_EQ(downsampler.downFilter.states[0][0], 0);
}

TEST(FDKaacEncInitDownsamplerTest, SelectsNarrowestFilterBelowKnownBandwidths) {
  DOWNSAMPLER downsampler = {};

  const INT result = FDKaacEnc_InitDownsampler(&downsampler, 200, 3);

  EXPECT_EQ(result, 1);
  EXPECT_EQ(downsampler.downFilter.Wc, 250);
  EXPECT_EQ(downsampler.downFilter.noCoeffs, 4);
  EXPECT_EQ(downsampler.delay, 5);
  EXPECT_EQ(downsampler.ratio, 3);
  EXPECT_EQ(downsampler.pending, 2);
}

TEST(FDKaacEncDownsampleTest, KeepsZeroInputSilent) {
  DOWNSAMPLER downsampler = {};
  INT_PCM input[] = {0, 0, 0, 0};
  INT_PCM output[] = {1, 1};
  INT outputSamples = -1;

  ASSERT_EQ(FDKaacEnc_InitDownsampler(&downsampler, 480, 2), 1);

  const INT result =
      FDKaacEnc_Downsample(&downsampler, input, 4, output, &outputSamples);

  EXPECT_EQ(result, 0);
  EXPECT_EQ(outputSamples, 2);
  EXPECT_EQ(output[0], 0);
  EXPECT_EQ(output[1], 0);
}
