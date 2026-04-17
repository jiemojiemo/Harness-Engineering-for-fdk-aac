#include <array>
#include <cmath>

#include <gtest/gtest.h>

#include "../../libSBRdec/src/HFgen_preFlat.h"
#include "../../libSBRdec/src/HFgen_preFlat_internal.h"

namespace {

template <size_t Slots, size_t Bands>
struct QmfBufferHarness {
  std::array<std::array<FIXP_DBL, Bands>, Slots> real = {};
  std::array<std::array<FIXP_DBL, Bands>, Slots> imag = {};
  std::array<FIXP_DBL*, Slots> realPtrs = {};
  std::array<FIXP_DBL*, Slots> imagPtrs = {};

  QmfBufferHarness() {
    for (size_t slot = 0; slot < Slots; ++slot) {
      realPtrs[slot] = real[slot].data();
      imagPtrs[slot] = imag[slot].data();
    }
  }
};

double ToDouble(FIXP_DBL value, int exponent = 0) {
  return std::ldexp(FX_DBL2DOUBLE(value), exponent);
}

}  // namespace

TEST(HfgenPreFlatPolyvalTest, ReturnsLastCoefficientWhenEvaluatedAtZero) {
  const std::array<FIXP_DBL, HFGEN_PREFLAT_POLY_ORDER + 1> coefficients = {
      FL2FXCONST_DBL(0.125f), FL2FXCONST_DBL(-0.0625f),
      FL2FXCONST_DBL(0.25f), FL2FXCONST_DBL(0.375f)};
  const std::array<int, HFGEN_PREFLAT_POLY_ORDER + 1> exponents = {0, 0, 0, 0};
  int outputExponent = -1;

  const FIXP_DBL result =
      polyval(coefficients.data(), exponents.data(), 0, &outputExponent);

  EXPECT_EQ(result, coefficients[3]);
  EXPECT_EQ(outputExponent, exponents[3]);
}

TEST(HfgenPreFlatPolyvalTest,
     PreservesAConstantPolynomialForPositiveAbscissas) {
  const std::array<FIXP_DBL, HFGEN_PREFLAT_POLY_ORDER + 1> coefficients = {
      FL2FXCONST_DBL(0.0f), FL2FXCONST_DBL(0.0f), FL2FXCONST_DBL(0.0f),
      FL2FXCONST_DBL(0.375f)};
  const std::array<int, HFGEN_PREFLAT_POLY_ORDER + 1> exponents = {0, 0, 0, 0};

  for (int x = 1; x <= 7; ++x) {
    int outputExponent = 0;
    const FIXP_DBL result =
        polyval(coefficients.data(), exponents.data(), x, &outputExponent);

    EXPECT_NEAR(ToDouble(result, outputExponent), 0.375, 1e-6);
  }
}

TEST(HfgenPreFlatPolyfitTest, ReconstructsCubicSamplesAcrossFiveBands) {
  std::array<FIXP_DBL, 5> samples = {};
  std::array<FIXP_DBL, HFGEN_PREFLAT_POLY_ORDER + 1> coefficients = {};
  std::array<int, HFGEN_PREFLAT_POLY_ORDER + 1> exponents = {};

  for (int x = 0; x < 5; ++x) {
    const double sample =
        0.10 + 0.02 * x + 0.01 * x * x + 0.005 * x * x * x;
    samples[x] = FL2FXCONST_DBL(sample);
  }

  polyfit(5, samples.data(), 0, coefficients.data(), exponents.data());

  for (int x = 0; x < 5; ++x) {
    int outputExponent = 0;
    const FIXP_DBL fitted =
        polyval(coefficients.data(), exponents.data(), x, &outputExponent);
    const double expected =
        0.10 + 0.02 * x + 0.01 * x * x + 0.005 * x * x * x;

    EXPECT_NEAR(ToDouble(fitted, outputExponent), expected, 2e-3);
  }
}

TEST(HfgenPreFlatGainVecTest,
     ReturnsUnityGainForSilentBandsWithoutPolynomialApproximation) {
  QmfBufferHarness<2, 4> qmf;
  std::array<FIXP_DBL, 4> gain = {};
  std::array<int, 4> gainExponent = {};
  int expectedExponent = 0;
  const FIXP_DBL expectedGain = f2Pow(FL2FXCONST_DBL(0.0f), 6, &expectedExponent);

  sbrDecoder_calculateGainVec(qmf.realPtrs.data(), qmf.imagPtrs.data(), 0, 0, 1,
                              gain.data(), gainExponent.data(), 4, 0, 2);

  for (int band = 0; band < 4; ++band) {
    EXPECT_EQ(gain[band], expectedGain);
    EXPECT_EQ(gainExponent[band], expectedExponent);
  }
}

TEST(HfgenPreFlatGainVecTest,
     ReturnsUnityGainForSilentBandsWhenPolynomialApproximationRuns) {
  QmfBufferHarness<12, 5> qmf;
  std::array<FIXP_DBL, 5> gain = {};
  std::array<int, 5> gainExponent = {};
  int expectedExponent = 0;
  const FIXP_DBL expectedGain =
      f2Pow(FL2FXCONST_DBL(0.0f), 6, &expectedExponent);

  sbrDecoder_calculateGainVec(qmf.realPtrs.data(), qmf.imagPtrs.data(), -20, -20,
                              9, gain.data(), gainExponent.data(), 5, 0, 12);

  for (int band = 0; band < 5; ++band) {
    EXPECT_EQ(gain[band], expectedGain);
    EXPECT_EQ(gainExponent[band], expectedExponent);
  }
}

TEST(HfgenPreFlatGainVecTest, FlattensBandsByBoostingLowerEnergyInputsMore) {
  QmfBufferHarness<6, 5> qmf;
  std::array<FIXP_DBL, 5> gain = {};
  std::array<int, 5> gainExponent = {};
  const std::array<double, 5> amplitudes = {0.04, 0.08, 0.16, 0.32, 0.64};

  for (size_t slot = 0; slot < qmf.real.size(); ++slot) {
    for (size_t band = 0; band < amplitudes.size(); ++band) {
      qmf.real[slot][band] = FL2FXCONST_DBL(amplitudes[band]);
    }
  }

  sbrDecoder_calculateGainVec(qmf.realPtrs.data(), qmf.imagPtrs.data(), 0, 0, 2,
                              gain.data(), gainExponent.data(), 5, 0, 6);

  const double gain0 = ToDouble(gain[0], gainExponent[0]);
  const double gain1 = ToDouble(gain[1], gainExponent[1]);
  const double gain2 = ToDouble(gain[2], gainExponent[2]);
  const double gain3 = ToDouble(gain[3], gainExponent[3]);
  const double gain4 = ToDouble(gain[4], gainExponent[4]);

  EXPECT_GT(gain0, gain1);
  EXPECT_GT(gain1, gain2);
  EXPECT_GT(gain2, gain3);
  EXPECT_GT(gain3, gain4);
  EXPECT_GT(gain0, 1.0);
  EXPECT_LT(gain4, 1.0);
}
