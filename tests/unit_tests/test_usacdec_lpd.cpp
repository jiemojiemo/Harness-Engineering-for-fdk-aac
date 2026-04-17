#include <gtest/gtest.h>

#include <array>

#include "mdct.h"
#include "usacdec_lpd.h"
#include "usacdec_const.h"

TEST(CLpdFacGetLengthTest, ReturnsLongLengthForNonShortBlock) {
  EXPECT_EQ(CLpd_FAC_getLength(1, 128), 128);
}

TEST(CLpdFacGetLengthTest, ReturnsHalfLengthForShortBlock) {
  EXPECT_EQ(CLpd_FAC_getLength(0, 128), 64);
}

TEST(UsacRandomSignTest, UpdatesSeedAndReturnsMaskedSignBit) {
  ULONG seed = 1;

  const int sign = UsacRandomSign(&seed);

  EXPECT_EQ(seed, 69074UL);
  EXPECT_EQ(sign, 0x10000);
}

TEST(FiltLPTest, UsesSymmetricNoiseSamplesWhenFiltering) {
  constexpr INT kAacOutDataHeadroom = MDCT_OUT_HEADROOM + 1;
  std::array<FIXP_DBL, 5> noiseStorage = {
      FL2FXCONST_DBL(0.5f), FL2FXCONST_DBL(0.0f), FL2FXCONST_DBL(0.5f),
      FL2FXCONST_DBL(0.25f), FL2FXCONST_DBL(0.125f)};
  std::array<FIXP_DBL, 3> syn = {};
  std::array<PCM_DEC, 3> out = {};
  const std::array<FIXP_SGL, 2> filt = {FL2FXCONST_SGL(0.0f),
                                        FL2FXCONST_SGL(0.25f)};
  FIXP_DBL *noise = noiseStorage.data() + 1;
  FIXP_DBL expectedNoise =
      fMultDiv2(noise[0], filt[0]) +
      fMult((noise[-1] >> 1) + (noise[1] >> 1), filt[1]);
  const PCM_DEC expected =
      (PCM_DEC)IMDCT_SCALE((syn[0] >> 1) - (expectedNoise >> 1),
                           kAacOutDataHeadroom - 1);

  filtLP(syn.data(), out.data(), noise, filt.data(), kAacOutDataHeadroom, 3,
         1);

  EXPECT_EQ(out[0], expected);
  EXPECT_LT(out[0], 0);
}

TEST(BassPf1SfDelayTest, KeepsSilentInputSilentWhenPitchGainIsNegative) {
  constexpr int kInputOffset = L_SUBFR + L_EXTRA + 64;
  std::array<FIXP_DBL, kInputOffset + 2 * L_SUBFR> synStorage = {};
  FIXP_DBL *syn = synStorage.data() + kInputOffset;
  std::array<INT, 16> pitch = {};
  std::array<FIXP_DBL, 16> pitchGain = {};
  std::array<PCM_DEC, 2 * L_SUBFR> synthOut = {};
  std::array<FIXP_DBL, L_FILT + L_SUBFR> memBpf = {};
  pitch.fill(34);
  pitchGain[0] = (FIXP_DBL)-123;

  bass_pf_1sf_delay(syn, pitch.data(), pitchGain.data(), 2 * L_SUBFR, L_SUBFR,
                    0, synthOut.data(), MDCT_OUT_HEADROOM + 1, memBpf.data());

  for (PCM_DEC sample : synthOut) {
    EXPECT_EQ(sample, (PCM_DEC)0);
  }
  for (FIXP_DBL state : memBpf) {
    EXPECT_EQ(state, (FIXP_DBL)0);
  }
}

TEST(BassPf1SfDelayTest, KeepsSilentInputSilentWhenPositivePitchGainIsClamped) {
  constexpr int kInputOffset = L_SUBFR + L_EXTRA + 64;
  std::array<FIXP_DBL, kInputOffset + L_SUBFR + 64> synStorage = {};
  FIXP_DBL *syn = synStorage.data() + kInputOffset;
  std::array<INT, 16> pitch = {};
  std::array<FIXP_DBL, 16> pitchGain = {};
  std::array<PCM_DEC, L_SUBFR> synthOut = {};
  std::array<FIXP_DBL, L_FILT + L_SUBFR> memBpf = {};
  pitch.fill(34);
  pitchGain[0] = (FIXP_DBL)(1 << 15);

  bass_pf_1sf_delay(syn, pitch.data(), pitchGain.data(), L_SUBFR, L_SUBFR,
                    L_SUBFR, synthOut.data(), MDCT_OUT_HEADROOM + 1,
                    memBpf.data());

  for (PCM_DEC sample : synthOut) {
    EXPECT_EQ(sample, (PCM_DEC)0);
  }
  for (FIXP_DBL state : memBpf) {
    EXPECT_EQ(state, (FIXP_DBL)0);
  }
}
