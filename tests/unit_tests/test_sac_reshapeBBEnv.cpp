#include <array>

#include <gtest/gtest.h>

#include "sac_bitdec.h"
#include "sac_dec.h"
#include "sac_reshapeBBEnv.h"

namespace {

constexpr int kStorageBands = 48;
constexpr int kInputChannels = 2;
constexpr int kLastStateIndex = 2 * MAX_OUTPUT_CHANNELS + MAX_INPUT_CHANNELS - 1;

struct ReshapeFixture {
  spatialDec decoder{};
  RESHAPE_BBENV_STATE state{};
  SPATIAL_BS_FRAME frame{};

  std::array<std::array<FIXP_DBL, kStorageBands>, MAX_OUTPUT_CHANNELS> dryReal{};
  std::array<std::array<FIXP_DBL, kStorageBands>, MAX_OUTPUT_CHANNELS> dryImag{};
  std::array<std::array<FIXP_DBL, kStorageBands>, MAX_OUTPUT_CHANNELS> wetReal{};
  std::array<std::array<FIXP_DBL, kStorageBands>, MAX_OUTPUT_CHANNELS> wetImag{};
  std::array<std::array<FIXP_DBL, kStorageBands>, kInputChannels> inputReal{};
  std::array<std::array<FIXP_DBL, kStorageBands>, kInputChannels> inputImag{};

  std::array<FIXP_DBL*, MAX_OUTPUT_CHANNELS> dryRealPtrs{};
  std::array<FIXP_DBL*, MAX_OUTPUT_CHANNELS> dryImagPtrs{};
  std::array<FIXP_DBL*, MAX_OUTPUT_CHANNELS> wetRealPtrs{};
  std::array<FIXP_DBL*, MAX_OUTPUT_CHANNELS> wetImagPtrs{};
  std::array<FIXP_DBL*, kInputChannels> inputRealPtrs{};
  std::array<FIXP_DBL*, kInputChannels> inputImagPtrs{};

  ReshapeFixture() {
    decoder.reshapeBBEnvState = &state;
    decoder.numInputChannels = 2;
    decoder.numOutputChannels = 2;
    decoder.hybridBands = kStorageBands;
    decoder.staticDecScale = 0;
    decoder.envQuantMode = 0;
    decoder.treeConfig = TREE_212;

    for (int ch = 0; ch < MAX_OUTPUT_CHANNELS; ++ch) {
      dryRealPtrs[ch] = dryReal[ch].data();
      dryImagPtrs[ch] = dryImag[ch].data();
      wetRealPtrs[ch] = wetReal[ch].data();
      wetImagPtrs[ch] = wetImag[ch].data();
    }
    decoder.hybOutputRealDry__FDK = dryRealPtrs.data();
    decoder.hybOutputImagDry__FDK = dryImagPtrs.data();
    decoder.hybOutputRealWet__FDK = wetRealPtrs.data();
    decoder.hybOutputImagWet__FDK = wetImagPtrs.data();

    for (int ch = 0; ch < kInputChannels; ++ch) {
      inputRealPtrs[ch] = inputReal[ch].data();
      inputImagPtrs[ch] = inputImag[ch].data();
    }
    decoder.hybInputReal__FDK = inputRealPtrs.data();
    decoder.hybInputImag__FDK = inputImagPtrs.data();
  }

  void FillHybridSignals(FIXP_DBL drySeed, FIXP_DBL wetSeed, FIXP_DBL inputSeed) {
    for (int ch = 0; ch < decoder.numOutputChannels; ++ch) {
      for (int band = 0; band < decoder.hybridBands; ++band) {
        dryReal[ch][band] = drySeed + (band << 10) + (ch << 8);
        dryImag[ch][band] = drySeed / 2 + (band << 9) + (ch << 7);
        wetReal[ch][band] = wetSeed + (band << 10) + (ch << 8);
        wetImag[ch][band] = wetSeed / 2 + (band << 9) + (ch << 7);
      }
    }

    for (int ch = 0; ch < decoder.numInputChannels; ++ch) {
      for (int band = 0; band < decoder.hybridBands; ++band) {
        inputReal[ch][band] = inputSeed + (band << 10) + (ch << 8);
        inputImag[ch][band] = inputSeed / 2 + (band << 9) + (ch << 7);
      }
    }
  }
};

TEST(InitBBEnvTest, ResetsStateAndOverridesTree212DownmixMapping) {
  ReshapeFixture fixture;
  fixture.state.normNrgPrev__FDK[0] = FL2FXCONST_DBL(0.25f);
  fixture.state.normNrgPrevSF[0] = 7;
  fixture.state.partNrgPrevSF[0] = 8;
  fixture.state.partNrgPrev2SF[0] = 9;
  fixture.state.frameNrgPrevSF[0] = 10;

  initBBEnv(&fixture.decoder, 1);

  EXPECT_EQ(fixture.decoder.row2channelDmxGES[0], 0);
  EXPECT_EQ(fixture.decoder.row2channelDmxGES[1], 0);
  EXPECT_EQ(fixture.state.normNrgPrev__FDK[0], FL2FXCONST_DBL(0.5f));
  EXPECT_EQ(fixture.state.normNrgPrev__FDK[kLastStateIndex], FL2FXCONST_DBL(0.5f));
  EXPECT_EQ(fixture.state.normNrgPrevSF[0], DFRACT_BITS - 1);
  EXPECT_EQ(fixture.state.partNrgPrevSF[0], 0);
  EXPECT_EQ(fixture.state.partNrgPrev2SF[0], 0);
  EXPECT_EQ(fixture.state.frameNrgPrevSF[0], 0);
  EXPECT_EQ(fixture.state.alpha__FDK, FL2FXCONST_DBL(0.99637845575f));
  EXPECT_EQ(fixture.state.beta__FDK, FL2FXCONST_DBL(0.96436909488f));
}

TEST(InitBBEnvTest, KeepsExistingStateWhenResetIsDisabled) {
  ReshapeFixture fixture;
  fixture.decoder.treeConfig = 6;
  fixture.state.normNrgPrev__FDK[0] = FL2FXCONST_DBL(0.25f);
  fixture.state.normNrgPrevSF[0] = 11;
  fixture.state.partNrgPrevSF[0] = 12;
  fixture.state.partNrgPrev2SF[0] = 13;
  fixture.state.frameNrgPrevSF[0] = 14;

  initBBEnv(&fixture.decoder, 0);

  EXPECT_EQ(fixture.decoder.row2channelDmxGES[0], -1);
  EXPECT_EQ(fixture.decoder.row2channelDmxGES[1], 2);
  EXPECT_EQ(fixture.state.normNrgPrev__FDK[0], FL2FXCONST_DBL(0.25f));
  EXPECT_EQ(fixture.state.normNrgPrevSF[0], 11);
  EXPECT_EQ(fixture.state.partNrgPrevSF[0], 12);
  EXPECT_EQ(fixture.state.partNrgPrev2SF[0], 13);
  EXPECT_EQ(fixture.state.frameNrgPrevSF[0], 14);
}

TEST(SpatialDecReshapeBBEnvTest, ShapesOnlyChannelsEnabledByFrameFlags) {
  ReshapeFixture fixture;
  fixture.decoder.envQuantMode = 1;
  fixture.FillHybridSignals((FIXP_DBL)1 << 20, (FIXP_DBL)1 << 19,
                            (FIXP_DBL)1 << 18);
  fixture.frame.tempShapeEnableChannelGES[0] = 1;
  fixture.frame.tempShapeEnableChannelGES[1] = 0;
  fixture.frame.bsEnvShapeData[0][0] = 4;

  initBBEnv(&fixture.decoder, 1);

  const FIXP_DBL activeRealBefore = fixture.dryReal[0][6];
  const FIXP_DBL activeImagBefore = fixture.dryImag[0][6];
  const FIXP_DBL inactiveRealBefore = fixture.dryReal[1][6];
  const FIXP_DBL inactiveImagBefore = fixture.dryImag[1][6];

  SpatialDecReshapeBBEnv(&fixture.decoder, &fixture.frame, 0);

  EXPECT_NE(fixture.dryReal[0][6], activeRealBefore);
  EXPECT_NE(fixture.dryImag[0][6], activeImagBefore);
  EXPECT_EQ(fixture.dryReal[1][6], inactiveRealBefore);
  EXPECT_EQ(fixture.dryImag[1][6], inactiveImagBefore);
}

TEST(SpatialDecReshapeBBEnvTest, LeavesLowBandZeroSignalsUnchanged) {
  ReshapeFixture fixture;
  fixture.decoder.hybridBands = 23;
  fixture.frame.tempShapeEnableChannelGES[0] = 1;
  fixture.frame.tempShapeEnableChannelGES[1] = 1;
  fixture.frame.bsEnvShapeData[0][0] = 2;
  fixture.frame.bsEnvShapeData[1][0] = 3;

  initBBEnv(&fixture.decoder, 1);

  SpatialDecReshapeBBEnv(&fixture.decoder, &fixture.frame, 0);

  EXPECT_EQ(fixture.dryReal[0][6], 0);
  EXPECT_EQ(fixture.dryImag[0][6], 0);
  EXPECT_EQ(fixture.dryReal[1][22], 0);
  EXPECT_EQ(fixture.dryImag[1][16], 0);
}

}  // namespace
