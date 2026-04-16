#include <gtest/gtest.h>

#include <array>

#include "autocorr2nd.h"

TEST(AutoCorr2ndRealTest, IsolatedImpulseProducesOnlyDiagonalCoefficients) {
  std::array<FIXP_DBL, 6> real = {
      FL2FXCONST_DBL(0.0), FL2FXCONST_DBL(0.0), FL2FXCONST_DBL(0.5),
      FL2FXCONST_DBL(0.0), FL2FXCONST_DBL(0.0), FL2FXCONST_DBL(0.0),
  };
  ACORR_COEFS ac = {};

  autoCorr2nd_real(&ac, real.data() + 2, 4);

  EXPECT_GT(ac.r11r, static_cast<FIXP_DBL>(0));
  EXPECT_EQ(ac.r11r, ac.r22r);
  EXPECT_EQ(ac.r01r, static_cast<FIXP_DBL>(0));
  EXPECT_EQ(ac.r12r, static_cast<FIXP_DBL>(0));
  EXPECT_EQ(ac.r02r, static_cast<FIXP_DBL>(0));
  EXPECT_GT(ac.det, static_cast<FIXP_DBL>(0));
}

TEST(AutoCorr2ndComplexTest, IsolatedImpulseProducesOnlyDiagonalCoefficients) {
  std::array<FIXP_DBL, 5> real = {
      FL2FXCONST_DBL(0.0), FL2FXCONST_DBL(0.0), FL2FXCONST_DBL(0.5),
      FL2FXCONST_DBL(0.0), FL2FXCONST_DBL(0.0),
  };
  std::array<FIXP_DBL, 5> imag = {
      FL2FXCONST_DBL(0.0), FL2FXCONST_DBL(0.0), FL2FXCONST_DBL(0.25),
      FL2FXCONST_DBL(0.0), FL2FXCONST_DBL(0.0),
  };
  ACORR_COEFS ac = {};

  autoCorr2nd_cplx(&ac, real.data() + 2, imag.data() + 2, 3);

  EXPECT_GT(ac.r00r, static_cast<FIXP_DBL>(0));
  EXPECT_EQ(ac.r00r, ac.r11r);
  EXPECT_EQ(ac.r11r, ac.r22r);
  EXPECT_EQ(ac.r01r, static_cast<FIXP_DBL>(0));
  EXPECT_EQ(ac.r12r, static_cast<FIXP_DBL>(0));
  EXPECT_EQ(ac.r01i, static_cast<FIXP_DBL>(0));
  EXPECT_EQ(ac.r12i, static_cast<FIXP_DBL>(0));
  EXPECT_EQ(ac.r02r, static_cast<FIXP_DBL>(0));
  EXPECT_EQ(ac.r02i, static_cast<FIXP_DBL>(0));
  EXPECT_GT(ac.det, static_cast<FIXP_DBL>(0));
}
