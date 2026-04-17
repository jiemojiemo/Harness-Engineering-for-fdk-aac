#include <algorithm>
#include <array>

#include <gtest/gtest.h>

#include "FDK_qmf_domain.h"
#include "sac_qmf.h"

namespace {

constexpr int kQmfBands = 64;
constexpr int kQmfStateWords = kQmfBands * (2 * QMF_NO_POLY - 1);
constexpr int kQmfAnalysisStateWords = kQmfBands * (2 * QMF_NO_POLY);

}  // namespace

TEST(CalculateSpaceSynthesisQmfTest, ReturnsInvalidHandleForNullDomain) {
  SACDEC_ERROR error =
      CalculateSpaceSynthesisQmf(nullptr, nullptr, nullptr, 1, nullptr);

  EXPECT_EQ(error, MPS_INVALID_HANDLE);
}

TEST(CalculateSpaceSynthesisQmfTest, ProducesOutputForImpulseInput) {
  FDK_QMF_DOMAIN_OUT domainOut{};
  std::array<FIXP_QSS, kQmfStateWords> states{};
  std::array<FIXP_DBL, kQmfBands> real{};
  std::array<FIXP_DBL, kQmfBands> imag{};
  std::array<PCM_MPS, kQmfBands> timeSig{};

  ASSERT_EQ(qmfInitSynthesisFilterBank(&domainOut.fb, states.data(), 1, 0,
                                       kQmfBands, kQmfBands, 0),
            0);
  real[0] = (FIXP_DBL)1 << 20;

  const SACDEC_ERROR error = CalculateSpaceSynthesisQmf(
      &domainOut, real.data(), imag.data(), 1, timeSig.data());

  EXPECT_EQ(error, MPS_OK);
  EXPECT_TRUE(std::any_of(timeSig.begin(), timeSig.end(),
                          [](PCM_MPS value) { return value != 0; }));
}

TEST(CalculateSpaceAnalysisQmfTest, ReturnsInvalidHandleForNullFilterbank) {
  SACDEC_ERROR error =
      CalculateSpaceAnalysisQmf(nullptr, nullptr, nullptr, nullptr);

  EXPECT_EQ(error, MPS_INVALID_HANDLE);
}

TEST(CalculateSpaceAnalysisQmfTest, ProducesOutputForImpulseInput) {
  QMF_FILTER_BANK analysisQmf{};
  std::array<FIXP_DBL, kQmfAnalysisStateWords> states{};
  std::array<PCM_MPS, kQmfBands> timeSig{};
  std::array<FIXP_DBL, kQmfBands> real{};
  std::array<FIXP_DBL, kQmfBands> imag{};

  ASSERT_EQ(qmfInitAnalysisFilterBank(&analysisQmf, states.data(), 1, 0,
                                      kQmfBands, kQmfBands, QMF_FLAG_CLDFB),
            0);
  timeSig[0] = 32767;

  const SACDEC_ERROR error = CalculateSpaceAnalysisQmf(
      &analysisQmf, timeSig.data(), real.data(), imag.data());

  EXPECT_EQ(error, MPS_OK);
  EXPECT_EQ(real[0], (FIXP_DBL)88);
  EXPECT_EQ(real[1], (FIXP_DBL)-86);
  EXPECT_EQ(real[2], (FIXP_DBL)-96);
  EXPECT_EQ(real[3], (FIXP_DBL)78);
  EXPECT_EQ(imag[0], (FIXP_DBL)88);
  EXPECT_EQ(imag[1], (FIXP_DBL)94);
  EXPECT_EQ(imag[2], (FIXP_DBL)-84);
  EXPECT_EQ(imag[3], (FIXP_DBL)-98);
}
