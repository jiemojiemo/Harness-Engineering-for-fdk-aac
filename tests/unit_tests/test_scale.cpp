#include <array>

#include <gtest/gtest.h>

#include "common_fix.h"
#include "scale.h"

TEST(ScaleValueTest, ScalesSinglePrecisionValueLeftForPositiveScale) {
  FIXP_SGL value = 3;

  FIXP_SGL scaled = scaleValue(value, 2);

  EXPECT_EQ(scaled, 12);
}

TEST(ScaleValueTest, ScalesSinglePrecisionValueRightForNegativeScale) {
  FIXP_SGL value = 16;

  FIXP_SGL scaled = scaleValue(value, -2);

  EXPECT_EQ(scaled, 4);
}

TEST(ScaleValueSaturateTest, SaturatesPositiveLeftShiftOverflow) {
  FIXP_DBL value = (FIXP_DBL)0x40000000;

  FIXP_DBL scaled = scaleValueSaturate(value, 1);

  EXPECT_EQ(scaled, (FIXP_DBL)MAXVAL_DBL);
}

TEST(ScaleValueSaturateTest, SaturatesNegativeLeftShiftOverflow) {
  FIXP_DBL value = (FIXP_DBL)-0x40000000;

  FIXP_DBL scaled = scaleValueSaturate(value, 2);

  EXPECT_EQ(scaled, (FIXP_DBL)MINVAL_DBL + (FIXP_DBL)1);
}

TEST(ScaleValueSaturateTest, ScalesLeftWhenHeadroomAllowsIt) {
  FIXP_DBL value = 5;

  FIXP_DBL scaled = scaleValueSaturate(value, 2);

  EXPECT_EQ(scaled, 20);
}

TEST(ScaleValueSaturateTest, ClearsRightShiftWhenMagnitudeIsTooSmall) {
  FIXP_DBL value = 1;

  FIXP_DBL scaled = scaleValueSaturate(value, -1);

  EXPECT_EQ(scaled, 0);
}

TEST(ScaleValueSaturateTest, ScalesRightWhenMagnitudeRemainsRepresentable) {
  FIXP_DBL value = 64;

  FIXP_DBL scaled = scaleValueSaturate(value, -1);

  EXPECT_EQ(scaled, 32);
}

TEST(SaturateShiftTest, UsesLeftShiftForNegativeScale) {
  LONG value = 100;
  INT scale = -1;

  EXPECT_EQ(SATURATE_SHIFT(value, scale, 16), 200);
}

TEST(SaturateShiftTest, UsesRightShiftForPositiveScale) {
  LONG value = 100;
  INT scale = 1;

  EXPECT_EQ(SATURATE_SHIFT(value, scale, 16), 50);
}

TEST(SaturateLeftShiftAltTest, ReturnsShiftedValueWhenInRange) {
  LONG value = 100;

  EXPECT_EQ(SATURATE_LEFT_SHIFT_ALT(value, 1, 16), 200);
}

TEST(SaturateLeftShiftAltTest, SaturatesPositiveValuesAboveRange) {
  LONG value = 20000;

  EXPECT_EQ(SATURATE_LEFT_SHIFT_ALT(value, 1, 16), 32767);
}

TEST(SaturateLeftShiftAltTest, SaturatesNegativeValuesAboveRange) {
  LONG value = -20000;

  EXPECT_EQ(SATURATE_LEFT_SHIFT_ALT(value, 1, 16), -32767);
}

TEST(ScaleValuesWithFactorTest, AppliesPositiveShiftAndHandlesRemainderSamples) {
  std::array<FIXP_DBL, 6> values = {
      (FIXP_DBL)(1 << 20),  (FIXP_DBL)(-(1 << 21)), (FIXP_DBL)(1 << 22),
      (FIXP_DBL)(-(1 << 23)), (FIXP_DBL)(1 << 24),  (FIXP_DBL)(-(1 << 25))};
  auto expected = values;
  const FIXP_DBL factor = FL2FXCONST_DBL(0.5f);
  const INT scalefactor = 1;
  const INT shift = scalefactor + 1;

  for (auto &value : expected) {
    value = fMultDiv2(value, factor);
    value <<= shift;
  }

  scaleValuesWithFactor(values.data(), factor, (INT)values.size(), scalefactor);

  EXPECT_EQ(values, expected);
}

TEST(ScaleValuesWithFactorTest, AppliesNegativeShiftAndHandlesRemainderSamples) {
  std::array<FIXP_DBL, 5> values = {
      (FIXP_DBL)(1 << 24), (FIXP_DBL)(-(1 << 25)), (FIXP_DBL)(1 << 26),
      (FIXP_DBL)(-(1 << 27)), (FIXP_DBL)(1 << 28)};
  auto expected = values;
  const FIXP_DBL factor = FL2FXCONST_DBL(0.75f);
  const INT scalefactor = -4;
  const INT shift = -(scalefactor + 1);

  for (auto &value : expected) {
    value = fMultDiv2(value, factor);
    value >>= shift;
  }

  scaleValuesWithFactor(values.data(), factor, (INT)values.size(), scalefactor);

  EXPECT_EQ(values, expected);
}

TEST(ScaleValuesVectorTest, HandlesSinglePrecisionPositiveNegativeAndZeroScale) {
  std::array<FIXP_SGL, 6> positive = {1, -2, 3, -4, 5, -6};
  std::array<FIXP_SGL, 5> negative = {32, -64, 96, -128, 160};
  std::array<FIXP_SGL, 4> unchanged = {7, -8, 9, -10};

  scaleValues(positive.data(), (INT)positive.size(), 2);
  scaleValues(negative.data(), (INT)negative.size(), -3);
  scaleValues(unchanged.data(), (INT)unchanged.size(), 0);

  EXPECT_EQ(positive, (std::array<FIXP_SGL, 6>{4, -8, 12, -16, 20, -24}));
  EXPECT_EQ(negative, (std::array<FIXP_SGL, 5>{4, -8, 12, -16, 20}));
  EXPECT_EQ(unchanged, (std::array<FIXP_SGL, 4>{7, -8, 9, -10}));
}

TEST(ScaleValuesVectorTest, HandlesDoublePrecisionPositiveNegativeAndZeroScale) {
  std::array<FIXP_DBL, 6> positive = {1, -2, 3, -4, 5, -6};
  std::array<FIXP_DBL, 5> negative = {32, -64, 96, -128, 160};
  std::array<FIXP_DBL, 4> unchanged = {7, -8, 9, -10};

  scaleValues(positive.data(), (INT)positive.size(), 3);
  scaleValues(negative.data(), (INT)negative.size(), -2);
  scaleValues(unchanged.data(), (INT)unchanged.size(), 0);

  EXPECT_EQ(positive, (std::array<FIXP_DBL, 6>{8, -16, 24, -32, 40, -48}));
  EXPECT_EQ(negative, (std::array<FIXP_DBL, 5>{8, -16, 24, -32, 40}));
  EXPECT_EQ(unchanged, (std::array<FIXP_DBL, 4>{7, -8, 9, -10}));
}

TEST(ScaleValuesSaturateTest, HandlesDoubleVectorZeroAndShiftedPaths) {
  std::array<FIXP_DBL, 4> unchanged = {11, -12, 13, -14};
  std::array<FIXP_DBL, 3> shifted = {
      (FIXP_DBL)0x40000000, (FIXP_DBL)-0x40000000, (FIXP_DBL)5};

  scaleValuesSaturate(unchanged.data(), (INT)unchanged.size(), 0);
  scaleValuesSaturate(shifted.data(), (INT)shifted.size(), 2);

  EXPECT_EQ(unchanged, (std::array<FIXP_DBL, 4>{11, -12, 13, -14}));
  EXPECT_EQ(shifted[0], (FIXP_DBL)MAXVAL_DBL);
  EXPECT_EQ(shifted[1], (FIXP_DBL)MINVAL_DBL + (FIXP_DBL)1);
  EXPECT_EQ(shifted[2], 20);
}

TEST(ScaleValuesSaturateTest, CopiesOrScalesDoubleSourceIntoDestination) {
  std::array<FIXP_DBL, 4> source = {16, -32, 48, -64};
  std::array<FIXP_DBL, 4> copied = {};
  std::array<FIXP_DBL, 5> shifted = {64, -128, 256, -512, 1024};

  scaleValuesSaturate(copied.data(), source.data(), (INT)source.size(), 0);
  scaleValuesSaturate(shifted.data(), shifted.data(), (INT)shifted.size(), -2);

  EXPECT_EQ(copied, source);
  EXPECT_EQ(shifted, (std::array<FIXP_DBL, 5>{16, -32, 64, -128, 256}));
}

TEST(ScaleValuesSaturateTest, ConvertsDoubleSourceToSinglePrecisionDestination) {
  std::array<FIXP_DBL, 5> source = {0, (FIXP_DBL)0x00010000, (FIXP_DBL)-0x00020000,
                                    (FIXP_DBL)0x00030000, (FIXP_DBL)-0x00040000};
  std::array<FIXP_SGL, 5> destination = {};

  scaleValuesSaturate(destination.data(), source.data(), (INT)source.size(), 1);

  EXPECT_EQ(destination[0],
            FX_DBL2FX_SGL(fAddSaturate(scaleValueSaturate(source[0], 1),
                                       (FIXP_DBL)0x8000)));
  EXPECT_EQ(destination[1],
            FX_DBL2FX_SGL(fAddSaturate(scaleValueSaturate(source[1], 1),
                                       (FIXP_DBL)0x8000)));
  EXPECT_EQ(destination[2],
            FX_DBL2FX_SGL(fAddSaturate(scaleValueSaturate(source[2], 1),
                                       (FIXP_DBL)0x8000)));
  EXPECT_EQ(destination[3],
            FX_DBL2FX_SGL(fAddSaturate(scaleValueSaturate(source[3], 1),
                                       (FIXP_DBL)0x8000)));
  EXPECT_EQ(destination[4],
            FX_DBL2FX_SGL(fAddSaturate(scaleValueSaturate(source[4], 1),
                                       (FIXP_DBL)0x8000)));
}

TEST(ScaleValuesSaturateTest, HandlesSinglePrecisionVectorAndSourceCopies) {
  std::array<FIXP_SGL, 4> unchanged = {11, -12, 13, -14};
  std::array<FIXP_SGL, 3> shifted = {16, -32, 64};
  std::array<FIXP_SGL, 4> source = {10, -20, 30, -40};
  std::array<FIXP_SGL, 4> copied = {};
  std::array<FIXP_SGL, 5> shiftedCopy = {80, -160, 320, -640, 1280};

  scaleValuesSaturate(unchanged.data(), (INT)unchanged.size(), 0);
  scaleValuesSaturate(shifted.data(), (INT)shifted.size(), 1);
  scaleValuesSaturate(copied.data(), source.data(), (INT)source.size(), 0);
  scaleValuesSaturate(shiftedCopy.data(), shiftedCopy.data(),
                      (INT)shiftedCopy.size(), -2);

  EXPECT_EQ(unchanged, (std::array<FIXP_SGL, 4>{11, -12, 13, -14}));
  EXPECT_EQ(shifted, (std::array<FIXP_SGL, 3>{32, -64, 128}));
  EXPECT_EQ(copied, source);
  EXPECT_EQ(shiftedCopy,
            (std::array<FIXP_SGL, 5>{20, -40, 80, -160, 320}));
}

TEST(ScaleValuesCopyTest, HandlesDoubleSourceWithZeroPositiveAndNegativeScale) {
  std::array<FIXP_DBL, 4> source = {15, -30, 45, -60};
  std::array<FIXP_DBL, 4> copied = {};
  std::array<FIXP_DBL, 6> positiveSource = {1, -2, 3, -4, 5, -6};
  std::array<FIXP_DBL, 6> positiveDestination = {};
  std::array<FIXP_DBL, 5> negativeSource = {64, -128, 256, -512, 1024};
  std::array<FIXP_DBL, 5> negativeDestination = {};

  scaleValues(copied.data(), source.data(), (INT)source.size(), 0);
  scaleValues(source.data(), source.data(), (INT)source.size(), 0);
  scaleValues(positiveDestination.data(), positiveSource.data(),
              (INT)positiveSource.size(), 2);
  scaleValues(negativeDestination.data(), negativeSource.data(),
              (INT)negativeSource.size(), -3);

  EXPECT_EQ(copied, (std::array<FIXP_DBL, 4>{15, -30, 45, -60}));
  EXPECT_EQ(source, (std::array<FIXP_DBL, 4>{15, -30, 45, -60}));
  EXPECT_EQ(positiveDestination,
            (std::array<FIXP_DBL, 6>{4, -8, 12, -16, 20, -24}));
  EXPECT_EQ(negativeDestination,
            (std::array<FIXP_DBL, 5>{8, -16, 32, -64, 128}));
}

TEST(ScaleValuesCopyTest, ConvertsDoubleSourceIntoPcmOutputForBothDirections) {
  std::array<FIXP_DBL, 6> positiveSource = {100, -200, 300, -400, 500, -600};
  std::array<FIXP_DBL, 5> negativeSource = {400, -800, 1200, -1600, 2000};
  std::array<FIXP_PCM, 6> positiveDestination = {};
  std::array<FIXP_PCM, 5> negativeDestination = {};

  scaleValues(positiveDestination.data(), positiveSource.data(),
              (INT)positiveSource.size(), DFRACT_BITS - SAMPLE_BITS + 1);
  scaleValues(negativeDestination.data(), negativeSource.data(),
              (INT)negativeSource.size(), DFRACT_BITS - SAMPLE_BITS - 1);

  EXPECT_EQ(positiveDestination,
            (std::array<FIXP_PCM, 6>{200, -400, 600, -800, 1000, -1200}));
  EXPECT_EQ(negativeDestination,
            (std::array<FIXP_PCM, 5>{200, -400, 600, -800, 1000}));
}

TEST(ScaleValuesCopyTest, HandlesSinglePrecisionSourceForZeroPositiveAndNegativeScale) {
  std::array<FIXP_SGL, 4> source = {12, -24, 36, -48};
  std::array<FIXP_SGL, 4> copied = {};
  std::array<FIXP_SGL, 6> positiveSource = {1, -2, 3, -4, 5, -6};
  std::array<FIXP_SGL, 6> positiveDestination = {};
  std::array<FIXP_SGL, 5> negativeSource = {64, -128, 256, -512, 1024};
  std::array<FIXP_SGL, 5> negativeDestination = {};

  scaleValues(copied.data(), source.data(), (INT)source.size(), 0);
  scaleValues(source.data(), source.data(), (INT)source.size(), 0);
  scaleValues(positiveDestination.data(), positiveSource.data(),
              (INT)positiveSource.size(), 3);
  scaleValues(negativeDestination.data(), negativeSource.data(),
              (INT)negativeSource.size(), -2);

  EXPECT_EQ(copied, (std::array<FIXP_SGL, 4>{12, -24, 36, -48}));
  EXPECT_EQ(source, (std::array<FIXP_SGL, 4>{12, -24, 36, -48}));
  EXPECT_EQ(positiveDestination,
            (std::array<FIXP_SGL, 6>{8, -16, 24, -32, 40, -48}));
  EXPECT_EQ(negativeDestination,
            (std::array<FIXP_SGL, 5>{16, -32, 64, -128, 256}));
}

TEST(GetScalefactorTest, ReportsHeadroomAcrossShortPcmAndFixedPointInputs) {
  std::array<SHORT, 4> shortValues = {0x0100, -0x0200, 0x0400, -0x0800};
  std::array<INT_PCM, 8> interleavedPcm = {0x0100, 99, -0x0200, 99,
                                            0x0400, 99, -0x0800, 99};
  std::array<FIXP_DBL, 4> doubleValues = {(FIXP_DBL)0x01000000, (FIXP_DBL)-0x02000000,
                                          (FIXP_DBL)0x04000000, (FIXP_DBL)-0x08000000};
  std::array<FIXP_SGL, 4> singleValues = {0x0100, -0x0200, 0x0400, -0x0800};

  SHORT shortMax = 0;
  for (SHORT value : shortValues) {
    shortMax |= (SHORT)(value ^ (value >> (SHORT_BITS - 1)));
  }

  INT_PCM pcmMax = 0;
  for (std::size_t i = 0; i < interleavedPcm.size(); i += 2) {
    const INT_PCM value = interleavedPcm[i];
    pcmMax |= (INT_PCM)(value ^ (value >> ((sizeof(INT_PCM) * 8) - 1)));
  }

  FIXP_DBL doubleMax = 0;
  for (FIXP_DBL value : doubleValues) {
    doubleMax |= (FIXP_DBL)((LONG)value ^ (LONG)(value >> (DFRACT_BITS - 1)));
  }

  FIXP_SGL singleMax = 0;
  for (FIXP_SGL value : singleValues) {
    singleMax |= (FIXP_SGL)(value ^ (value >> (FRACT_BITS - 1)));
  }

  EXPECT_EQ(getScalefactorShort(shortValues.data(), (INT)shortValues.size()),
            fixmax_I((INT)0, (INT)(fixnormz_D((INT)shortMax) - 1 -
                                   (DFRACT_BITS - SHORT_BITS))));
  EXPECT_EQ(getScalefactorPCM(interleavedPcm.data(), 4, 2),
            fixmax_I((INT)0, (INT)(fixnormz_D((INT)pcmMax) - 1 -
                                   (DFRACT_BITS - SAMPLE_BITS))));
  EXPECT_EQ(getScalefactor(doubleValues.data(), (INT)doubleValues.size()),
            fixmax_I((INT)0, (INT)(fixnormz_D(doubleMax) - 1)));
  EXPECT_EQ(getScalefactor(singleValues.data(), (INT)singleValues.size()),
            fixmax_I((INT)0, (INT)(fixnormz_S(singleMax)) - 1));
}
