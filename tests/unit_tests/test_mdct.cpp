#include <array>

#include <gtest/gtest.h>

#include "FDK_tools_rom.h"
#include "fixpoint_math.h"
#include "mdct.h"

namespace {

struct MdctHarness {
  mdct_t state = {};
  std::array<FIXP_DBL, 64> overlap = {};

  MdctHarness() { mdct_init(&state, overlap.data(), overlap.size()); }
};

void PrimeImltState(mdct_t *state, const FIXP_WTP *window, int tl, int fr,
                    int nr) {
  state->prev_tl = tl;
  state->prev_fr = fr;
  state->prev_nr = nr;
  state->prev_wrs = window;
}

INT RunSmallImlt(mdct_t *state, int flags = 0, int noOutSamples = 16,
                 FIXP_DBL gain = (FIXP_DBL)0) {
  const FIXP_WTP *window = FDKgetWindowSlope(8, 0);
  EXPECT_NE(window, nullptr);
  std::array<FIXP_DBL, 16> output = {};
  std::array<FIXP_DBL, 16> spectrum = {};
  std::array<SHORT, 1> scalefactor = {{0}};

  return imlt_block(state, output.data(), spectrum.data(), scalefactor.data(),
                    1, noOutSamples, 16, window, 8, window, 8, gain, flags);
}

}  // namespace

TEST(MdctInitTest, StoresOverlapBufferAndResetsHistory) {
  MdctHarness harness;

  EXPECT_EQ(harness.state.overlap.freq, harness.overlap.data());
  EXPECT_EQ(harness.state.prev_fr, 0);
  EXPECT_EQ(harness.state.prev_nr, 0);
  EXPECT_EQ(harness.state.prev_tl, 0);
  EXPECT_EQ(harness.state.ov_size, static_cast<int>(harness.overlap.size()));
  EXPECT_EQ(harness.state.prevAliasSymmetry, 0);
  EXPECT_EQ(harness.state.prevPrevAliasSymmetry, 0);
  EXPECT_EQ(harness.state.pFacZir, nullptr);
  EXPECT_EQ(harness.state.pAsymOvlp, nullptr);
}

TEST(ImdctGainTest, HandlesZeroLengthWithoutChangingMantissa) {
  FIXP_DBL gain = FL2FXCONST_DBL(0.25f);
  int exponent = 3;

  imdct_gain(&gain, &exponent, 0);

  EXPECT_EQ(gain, FL2FXCONST_DBL(0.25f));
  EXPECT_EQ(exponent, -14);
}

TEST(ImdctGainTest, LeavesRadixTwoMantissaUnchanged) {
  FIXP_DBL gain = FL2FXCONST_DBL(0.25f);
  int exponent = 0;

  imdct_gain(&gain, &exponent, 1024);

  EXPECT_EQ(gain, FL2FXCONST_DBL(0.25f));
  EXPECT_EQ(exponent, -27);
}

TEST(ImdctGainTest, SuppliesMantissaForSupportedNonRadixLengths) {
  struct Case {
    int transform_length;
    FIXP_DBL expected_gain;
    int expected_exponent;
  };
  const std::array<Case, 3> cases = {{
      {960, FL2FXCONST_DBL(0.53333333333333333333f), -26},
      {768, FL2FXCONST_DBL(2.0 / 3.0f), -26},
      {160, FL2FXCONST_DBL(0.53333333333333333333f), -24},
  }};

  for (const auto &test_case : cases) {
    FIXP_DBL gain = (FIXP_DBL)0;
    int exponent = 0;

    imdct_gain(&gain, &exponent, test_case.transform_length);

    EXPECT_EQ(gain, test_case.expected_gain);
    EXPECT_EQ(exponent, test_case.expected_exponent);
  }
}

TEST(ImdctGainTest, MultipliesExistingMantissaForSupportedNonRadixLengths) {
  struct Case {
    int transform_length;
    FIXP_DBL factor;
  };
  const std::array<Case, 3> cases = {{
      {960, FL2FXCONST_DBL(0.53333333333333333333f)},
      {768, FL2FXCONST_DBL(2.0 / 3.0f)},
      {160, FL2FXCONST_DBL(0.53333333333333333333f)},
  }};

  for (const auto &test_case : cases) {
    const FIXP_DBL initial_gain = FL2FXCONST_DBL(0.5f);
    FIXP_DBL gain = initial_gain;
    int exponent = 0;

    imdct_gain(&gain, &exponent, test_case.transform_length);

    EXPECT_EQ(gain, fMult(initial_gain, test_case.factor));
  }
}

TEST(ImdctDrainTest, LeavesBufferUntouchedWhenThereIsNoRoom) {
  MdctHarness harness;
  harness.state.ov_offset = 2;
  std::array<FIXP_DBL, 2> output = {{11, 22}};

  EXPECT_EQ(imdct_drain(&harness.state, output.data(), 0), 0);
  EXPECT_EQ(harness.state.ov_offset, 2);
  EXPECT_EQ(output[0], 11);
  EXPECT_EQ(output[1], 22);
}

TEST(ImdctDrainTest, CopiesBufferedSamplesAndClearsOffset) {
  MdctHarness harness;
  harness.state.ov_offset = 3;
  harness.overlap[0] = 10;
  harness.overlap[1] = -20;
  harness.overlap[2] = 30;
  std::array<FIXP_DBL, 3> output = {};

  EXPECT_EQ(imdct_drain(&harness.state, output.data(), output.size()), 3);
  EXPECT_EQ(output[0], 10);
  EXPECT_EQ(output[1], -20);
  EXPECT_EQ(output[2], 30);
  EXPECT_EQ(harness.state.ov_offset, 0);
}

TEST(ImdctCopyOverlapTest, CopiesTimeBufferAndNegatedFrequencyTail) {
  MdctHarness harness;
  harness.state.ov_offset = 2;
  harness.state.prev_nr = 2;
  harness.overlap[0] = 7;
  harness.overlap[1] = 8;
  harness.overlap[harness.overlap.size() - 1] = 9;
  harness.overlap[harness.overlap.size() - 2] = -10;
  std::array<FIXP_DBL, 4> output = {};

  EXPECT_EQ(imdct_copy_ov_and_nr(&harness.state, output.data(), output.size()),
            4);

  EXPECT_EQ(output[0], 7);
  EXPECT_EQ(output[1], 8);
  EXPECT_EQ(output[2], -9);
  EXPECT_EQ(output[3], 10);
  EXPECT_EQ(harness.state.ov_offset, 2);
}

TEST(ImdctCopyOverlapTest, PreservesFrequencySignForPreviousAliasSymmetry) {
  MdctHarness harness;
  harness.state.prevPrevAliasSymmetry = 1;
  harness.state.prev_nr = 2;
  harness.overlap[harness.overlap.size() - 1] = 9;
  harness.overlap[harness.overlap.size() - 2] = -10;
  std::array<FIXP_DBL, 2> output = {};

  EXPECT_EQ(imdct_copy_ov_and_nr(&harness.state, output.data(), output.size()),
            2);

  EXPECT_EQ(output[0], 9);
  EXPECT_EQ(output[1], -10);
}

TEST(ImdctAdaptParametersTest, InitializesPreviousWindowState) {
  MdctHarness harness;
  const FIXP_WTP *window = FDKgetWindowSlope(8, 0);
  ASSERT_NE(window, nullptr);
  int fl = 8;
  int nl = 4;

  imdct_adapt_parameters(&harness.state, &fl, &nl, 16, window, 16);

  EXPECT_EQ(fl, 8);
  EXPECT_EQ(nl, 4);
  EXPECT_EQ(harness.state.prev_wrs, window);
  EXPECT_EQ(harness.state.prev_fr, 8);
  EXPECT_EQ(harness.state.prev_nr, 4);
  EXPECT_EQ(harness.state.prev_tl, 16);
}

TEST(ImdctAdaptParametersTest, ShrinksCurrentOverlapWhenPreviousSlopeIsLarger) {
  MdctHarness harness;
  const FIXP_WTP *window = FDKgetWindowSlope(8, 0);
  ASSERT_NE(window, nullptr);
  harness.state.prev_tl = 16;
  harness.state.prev_fr = 8;
  harness.state.prev_nr = 2;
  int fl = 4;
  int nl = 6;

  imdct_adapt_parameters(&harness.state, &fl, &nl, 16, window, 16);

  EXPECT_EQ(fl, 8);
  EXPECT_EQ(nl, 4);
  EXPECT_EQ(harness.state.prev_fr, 8);
  EXPECT_EQ(harness.state.prev_nr, 2);
}

TEST(ImdctAdaptParametersTest, UsesCurrentSlopeWhenItCanExtendPreviousOverlap) {
  MdctHarness harness;
  const FIXP_WTP *window = FDKgetWindowSlope(8, 0);
  ASSERT_NE(window, nullptr);
  harness.state.prev_tl = 16;
  harness.state.prev_fr = 4;
  harness.state.prev_nr = 8;
  int fl = 8;
  int nl = 4;

  imdct_adapt_parameters(&harness.state, &fl, &nl, 16, window, 16);

  EXPECT_EQ(fl, 8);
  EXPECT_EQ(nl, 4);
  EXPECT_EQ(harness.state.prev_fr, 8);
  EXPECT_EQ(harness.state.prev_nr, 6);
}

TEST(ImltBlockTest, RunsBasePathAndUpdatesHistory) {
  MdctHarness harness;
  const FIXP_WTP *window = FDKgetWindowSlope(8, 0);
  ASSERT_NE(window, nullptr);
  PrimeImltState(&harness.state, window, 16, 8, 4);

  EXPECT_EQ(RunSmallImlt(&harness.state), 16);

  EXPECT_EQ(harness.state.prev_fr, 8);
  EXPECT_EQ(harness.state.prev_nr, 4);
  EXPECT_EQ(harness.state.prevAliasSymmetry, 0);
  EXPECT_EQ(harness.state.prevPrevAliasSymmetry, 0);
}

TEST(ImltBlockTest, UsesCurrentAliasSymmetryTransform) {
  MdctHarness harness;
  const FIXP_WTP *window = FDKgetWindowSlope(8, 0);
  ASSERT_NE(window, nullptr);
  PrimeImltState(&harness.state, window, 16, 8, 4);

  EXPECT_EQ(RunSmallImlt(&harness.state, MLT_FLAG_CURR_ALIAS_SYMMETRY), 16);

  EXPECT_EQ(harness.state.prevAliasSymmetry, MLT_FLAG_CURR_ALIAS_SYMMETRY);
  EXPECT_EQ(harness.state.prevPrevAliasSymmetry, 0);
}

TEST(ImltBlockTest, UsesPreviousAliasSymmetryTransform) {
  MdctHarness harness;
  const FIXP_WTP *window = FDKgetWindowSlope(8, 0);
  ASSERT_NE(window, nullptr);
  PrimeImltState(&harness.state, window, 16, 8, 4);
  harness.state.prevAliasSymmetry = 1;

  EXPECT_EQ(RunSmallImlt(&harness.state), 16);

  EXPECT_EQ(harness.state.prevAliasSymmetry, 0);
  EXPECT_EQ(harness.state.prevPrevAliasSymmetry, 1);
}

TEST(ImltBlockTest, HandlesBothPreviousAliasFlagsSet) {
  MdctHarness harness;
  const FIXP_WTP *window = FDKgetWindowSlope(8, 0);
  ASSERT_NE(window, nullptr);
  PrimeImltState(&harness.state, window, 16, 8, 4);
  harness.state.prevAliasSymmetry = 1;
  harness.state.prevPrevAliasSymmetry = 1;

  EXPECT_EQ(RunSmallImlt(&harness.state, MLT_FLAG_CURR_ALIAS_SYMMETRY), 16);

  EXPECT_EQ(harness.state.prevAliasSymmetry, MLT_FLAG_CURR_ALIAS_SYMMETRY);
  EXPECT_EQ(harness.state.prevPrevAliasSymmetry, 1);
}

TEST(ImltBlockTest, HandlesPreviousPreviousAliasWithoutPreviousAlias) {
  MdctHarness harness;
  const FIXP_WTP *window = FDKgetWindowSlope(8, 0);
  ASSERT_NE(window, nullptr);
  PrimeImltState(&harness.state, window, 16, 8, 4);
  harness.state.prevPrevAliasSymmetry = 1;

  EXPECT_EQ(RunSmallImlt(&harness.state), 16);

  EXPECT_EQ(harness.state.prevAliasSymmetry, 0);
  EXPECT_EQ(harness.state.prevPrevAliasSymmetry, 0);
}

TEST(ImltBlockTest, AppliesNonZeroGain) {
  MdctHarness harness;
  const FIXP_WTP *window = FDKgetWindowSlope(8, 0);
  ASSERT_NE(window, nullptr);
  PrimeImltState(&harness.state, window, 16, 8, 4);

  EXPECT_EQ(RunSmallImlt(&harness.state, 0, 16, FL2FXCONST_DBL(0.5f)), 16);
}

TEST(ImltBlockTest, DivertsOutputWhenRequestedSamplesAreAlreadySatisfied) {
  MdctHarness harness;
  const FIXP_WTP *window = FDKgetWindowSlope(8, 0);
  ASSERT_NE(window, nullptr);
  PrimeImltState(&harness.state, window, 16, 8, 4);

  EXPECT_EQ(RunSmallImlt(&harness.state, 0, 0), 0);

  EXPECT_EQ(harness.state.ov_offset, 16);
}

TEST(ImltBlockTest, PurgesBufferedOutputBeforeTransformingNextSpectrum) {
  MdctHarness harness;
  const FIXP_WTP *window = FDKgetWindowSlope(8, 0);
  ASSERT_NE(window, nullptr);
  PrimeImltState(&harness.state, window, 16, 8, 4);
  harness.state.ov_offset = 2;
  harness.overlap[0] = 100;
  harness.overlap[1] = -200;
  std::array<FIXP_DBL, 18> output = {};
  std::array<FIXP_DBL, 16> spectrum = {};
  std::array<SHORT, 1> scalefactor = {{0}};

  EXPECT_EQ(imlt_block(&harness.state, output.data(), spectrum.data(),
                       scalefactor.data(), 1, 18, 16, window, 8, window, 8,
                       (FIXP_DBL)0, 0),
            18);

  EXPECT_EQ(output[0], 100);
  EXPECT_EQ(output[1], -200);
  EXPECT_EQ(harness.state.ov_offset, 0);
}

TEST(ImltBlockTest, ConsumesFacZirOnPreviousNrSegment) {
  MdctHarness harness;
  const FIXP_WTP *window = FDKgetWindowSlope(8, 0);
  ASSERT_NE(window, nullptr);
  PrimeImltState(&harness.state, window, 16, 8, 4);
  std::array<FIXP_DBL, 4> fac = {{1, 2, 3, 4}};
  harness.state.pFacZir = fac.data();

  EXPECT_EQ(RunSmallImlt(&harness.state), 16);

  EXPECT_EQ(harness.state.pFacZir, nullptr);
}

TEST(ImltBlockTest, ConsumesFacZirAfterWindowCrossing) {
  MdctHarness harness;
  const FIXP_WTP *window = FDKgetWindowSlope(8, 0);
  ASSERT_NE(window, nullptr);
  PrimeImltState(&harness.state, window, 16, 8, 2);
  std::array<FIXP_DBL, 4> fac = {{1, 2, 3, 4}};
  harness.state.pFacZir = fac.data();

  EXPECT_EQ(RunSmallImlt(&harness.state), 14);

  EXPECT_EQ(harness.state.pFacZir, nullptr);
}

TEST(ImltBlockTest, ConsumesAsymmetricOverlap) {
  MdctHarness harness;
  const FIXP_WTP *window = FDKgetWindowSlope(8, 0);
  ASSERT_NE(window, nullptr);
  PrimeImltState(&harness.state, window, 16, 8, 4);
  std::array<FIXP_DBL, 4> asym = {{1, 2, 3, 4}};
  harness.state.pAsymOvlp = asym.data();

  EXPECT_EQ(RunSmallImlt(&harness.state), 16);

  EXPECT_EQ(harness.state.pAsymOvlp, nullptr);
}
