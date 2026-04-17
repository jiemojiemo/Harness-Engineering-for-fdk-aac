#include <gtest/gtest.h>

#include <array>

#include "mdct.h"
#include "usacdec_lpd.h"
#include "usacdec_const.h"

namespace {

template <int kOutputLength>
struct BassPostFilterResult {
  std::array<PCM_DEC, kOutputLength> synthOut = {};
  std::array<FIXP_DBL, L_FILT + L_SUBFR> memBpf = {};
};

}  // namespace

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
  std::array<FIXP_DBL, 3> syn = {FL2FXCONST_DBL(0.0f),
                                 FL2FXCONST_DBL(0.125f),
                                 FL2FXCONST_DBL(-0.125f)};
  std::array<PCM_DEC, 3> out = {};
  const std::array<FIXP_SGL, 2> filt = {FL2FXCONST_SGL(0.0f),
                                        FL2FXCONST_SGL(0.25f)};
  FIXP_DBL *noise = noiseStorage.data() + 1;
  const std::array<PCM_DEC, 3> expected = {
      (PCM_DEC)-134217728, (PCM_DEC)100663296, (PCM_DEC)-218103808};

  filtLP(syn.data(), out.data(), noise, filt.data(), kAacOutDataHeadroom, 3,
         1);

  EXPECT_EQ(out, expected);
}

TEST(BassPf1SfDelayTest, NegativePitchGainMatchesZeroGainOnNonZeroInput) {
  auto runWithGain = [](FIXP_DBL gain) {
    constexpr int kInputOffset = L_SUBFR + L_EXTRA + 64;
    std::array<FIXP_DBL, kInputOffset + 2 * L_SUBFR> synStorage = {};
    FIXP_DBL *syn = synStorage.data() + kInputOffset;
    std::array<INT, 16> pitch = {};
    std::array<FIXP_DBL, 16> pitchGain = {};
    BassPostFilterResult<2 * L_SUBFR> result;
    for (int i = -L_SUBFR; i < 2 * L_SUBFR; ++i) {
      syn[i] = FL2FXCONST_DBL(0.125f);
    }
    pitch.fill(34);
    pitchGain[0] = gain;

    bass_pf_1sf_delay(syn, pitch.data(), pitchGain.data(), 2 * L_SUBFR,
                      L_SUBFR, 0, result.synthOut.data(),
                      MDCT_OUT_HEADROOM + 1, result.memBpf.data());

    return result;
  };

  const BassPostFilterResult<2 * L_SUBFR> negativeGain =
      runWithGain((FIXP_DBL)-123);
  const BassPostFilterResult<2 * L_SUBFR> zeroGain =
      runWithGain((FIXP_DBL)0);

  EXPECT_EQ(negativeGain.synthOut, zeroGain.synthOut);
  EXPECT_EQ(negativeGain.memBpf, zeroGain.memBpf);
  EXPECT_EQ(negativeGain.synthOut[0], (PCM_DEC)134217728);
  EXPECT_EQ(negativeGain.synthOut[127], (PCM_DEC)134217728);
}

TEST(BassPf1SfDelayTest, LargePitchGainMatchesMaximumGainOnNonZeroInput) {
  auto runWithGain = [](FIXP_DBL gain) {
    constexpr int kInputOffset = L_SUBFR + L_EXTRA + 64;
    std::array<FIXP_DBL, kInputOffset + L_SUBFR + 64> synStorage = {};
    FIXP_DBL *syn = synStorage.data() + kInputOffset;
    std::array<INT, 16> pitch = {};
    std::array<FIXP_DBL, 16> pitchGain = {};
    BassPostFilterResult<L_SUBFR> result;
    for (int i = -L_SUBFR - L_EXTRA - 34; i < L_SUBFR + 64; ++i) {
      int remainder = i % 7;
      if (remainder < 0) {
        remainder += 7;
      }
      syn[i] = FL2FXCONST_DBL((float)(remainder - 3) / 32.0f);
    }
    pitch.fill(34);
    pitchGain[0] = gain;

    bass_pf_1sf_delay(syn, pitch.data(), pitchGain.data(), L_SUBFR, L_SUBFR,
                      L_SUBFR, result.synthOut.data(), MDCT_OUT_HEADROOM + 1,
                      result.memBpf.data());

    return result;
  };

  const BassPostFilterResult<L_SUBFR> largeGain =
      runWithGain((FIXP_DBL)(1 << 15));
  const BassPostFilterResult<L_SUBFR> maximumGain =
      runWithGain((FIXP_DBL)(1 << 14));

  EXPECT_EQ(largeGain.synthOut, maximumGain.synthOut);
  EXPECT_EQ(largeGain.memBpf, maximumGain.memBpf);
  EXPECT_EQ(largeGain.synthOut[63], (PCM_DEC)105175279);
  EXPECT_EQ(largeGain.memBpf[12], (FIXP_DBL)-58716672);
}
