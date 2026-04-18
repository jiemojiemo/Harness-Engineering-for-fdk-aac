#include <algorithm>
#include <array>
#include <initializer_list>
#include <utility>

#include <gtest/gtest.h>

#include "usacdec_const.h"
#include "usacdec_fac.h"

#define CLpd_FAC_GetMemory CLpd_FAC_GetMemory_for_test
#define CLpd_FAC_Read CLpd_FAC_Read_for_test
#define CFac_ApplyGains CFac_ApplyGains_for_test
#define CLpd_FAC_Mdct2Acelp CLpd_FAC_Mdct2Acelp_for_test
#define CLpd_FAC_Acelp2Mdct CLpd_FAC_Acelp2Mdct_for_test
#include "../../libAACdec/src/usacdec_fac.cpp"
#undef CLpd_FAC_GetMemory
#undef CLpd_FAC_Read
#undef CFac_ApplyGains
#undef CLpd_FAC_Mdct2Acelp
#undef CLpd_FAC_Acelp2Mdct

namespace {

template <size_t N>
FDK_BITSTREAM MakeReader(
    std::array<UCHAR, N>* buffer,
    std::initializer_list<std::pair<UINT, UINT>> bitFields) {
  FDK_BITSTREAM writer = {};
  FDKinitBitStream(&writer, buffer->data(), buffer->size(), 0, BS_WRITER);
  for (const auto& field : bitFields) {
    FDKwriteBits(&writer, field.first, field.second);
  }

  FDK_BITSTREAM reader = {};
  FDKinitBitStream(&reader, buffer->data(), buffer->size(),
                   FDKgetValidBits(&writer), BS_READER);
  return reader;
}

FDK_BITSTREAM MakeInvalidAvqReader(std::array<UCHAR, 64>* buffer) {
  FDK_BITSTREAM writer = {};
  FDKinitBitStream(&writer, buffer->data(), buffer->size(), 0, BS_WRITER);
  FDKwriteBits(&writer, 3, 2);
  for (int i = 0; i < 37; ++i) {
    FDKwriteBits(&writer, 1, 1);
  }
  FDKwriteBits(&writer, 0, 1);
  FDKwriteBits(&writer, 0, 12);
  for (int i = 0; i < 8; ++i) {
    FDKwriteBits(&writer, 0, 19);
  }

  FDK_BITSTREAM reader = {};
  FDKinitBitStream(&reader, buffer->data(), buffer->size(),
                   FDKgetValidBits(&writer), BS_READER);
  return reader;
}

TEST(CLpdFacGetMemoryTest, ReturnsFirstFreeSpectralSlotAndAdvancesState) {
  CAacDecoderChannelInfo channelInfo = {};
  std::array<FIXP_DBL, 8 * 32> spectral = {};
  UCHAR mod[NB_DIV] = {1, 0, 0, 0};
  int state = 0;

  channelInfo.pSpectralCoefficient = spectral.data();
  channelInfo.granuleLength = 32;

  FIXP_DBL* memory = CLpd_FAC_GetMemory(&channelInfo, mod, &state);

  EXPECT_EQ(memory, spectral.data() + 2 * channelInfo.granuleLength);
  EXPECT_EQ(state, 3);
}

TEST(CLpdFacGetMemoryTest, FallsBackToDedicatedFacBufferWhenAllSlotsAreBusy) {
  CAacDecoderChannelInfo channelInfo = {};
  std::array<FIXP_DBL, 8 * 32> spectral = {};
  UCHAR mod[NB_DIV] = {1, 1, 1, 1};
  int state = 0;

  channelInfo.pSpectralCoefficient = spectral.data();
  channelInfo.granuleLength = 32;
  channelInfo.data.usac.fac_data0[0] = (FIXP_DBL)321;

  FIXP_DBL* memory = CLpd_FAC_GetMemory(&channelInfo, mod, &state);

  EXPECT_EQ(memory, channelInfo.data.usac.fac_data0);
  EXPECT_EQ(memory[0], (FIXP_DBL)321);
  EXPECT_EQ(state, 9);
}

TEST(CLpdFacReadTest, DecodesZeroAvqWithoutGain) {
  std::array<UCHAR, 4> buffer = {};
  FDK_BITSTREAM bitstream = MakeReader(&buffer, {{0, 1}});
  std::array<FIXP_DBL, 8> fac = {};
  std::array<SCHAR, 2> facScale = {};
  fac.fill((FIXP_DBL)123);

  const int result = CLpd_FAC_Read(&bitstream, fac.data(), facScale.data(), 8,
                                   0, 1);

  EXPECT_EQ(result, 0);
  EXPECT_TRUE(
      std::all_of(fac.begin(), fac.end(), [](FIXP_DBL v) { return v == 0; }));
  EXPECT_GE(facScale[1], 0);
}

TEST(CLpdFacReadTest, AppliesGainAfterSuccessfulAvqDecode) {
  std::array<UCHAR, 8> buffer = {};
  FDK_BITSTREAM bitstream = MakeReader(&buffer, {{0x20, 7}, {0, 1}});
  std::array<FIXP_DBL, 8> fac = {};
  std::array<SCHAR, 2> facScale = {};
  fac.fill((FIXP_DBL)123);

  const int result = CLpd_FAC_Read(&bitstream, fac.data(), facScale.data(), 8,
                                   1, 0);

  EXPECT_EQ(result, 0);
  EXPECT_TRUE(
      std::all_of(fac.begin(), fac.end(), [](FIXP_DBL v) { return v == 0; }));
  EXPECT_GT(facScale[0], 0);
}

TEST(CLpdFacReadTest, RejectsInvalidAvqPayload) {
  std::array<UCHAR, 64> buffer = {};
  FDK_BITSTREAM bitstream = MakeInvalidAvqReader(&buffer);
  std::array<FIXP_DBL, 8> fac = {};
  std::array<SCHAR, 1> facScale = {};

  EXPECT_EQ(CLpd_FAC_Read(&bitstream, fac.data(), facScale.data(), 8, 0, 0),
            -1);
}

TEST(CFacSynFiltZeroTest, AppliesPredictionFromEarlierOutputSamples) {
  std::array<FIXP_LPC, M_LP_FILTER_ORDER> coeff = {};
  std::array<FIXP_DBL, 4> signal = {FL2FXCONST_DBL(0.25f), 0, 0, 0};

  Syn_filt_zero(coeff.data(), 0, signal.size(), signal.data());

  EXPECT_EQ(signal[0], FL2FXCONST_DBL(0.25f));
  EXPECT_EQ(signal[1], 0);

  coeff[0] = FL2FXCONST_LPC(0.5f);
  signal = {FL2FXCONST_DBL(0.25f), 0, 0, 0};

  Syn_filt_zero(coeff.data(), 0, signal.size(), signal.data());

  EXPECT_EQ(signal[0], FL2FXCONST_DBL(0.25f));
  EXPECT_NE(signal[1], 0);
}

TEST(CFacCalcFacSignalTest, ProducesTimeSignalFromFacSpectrum) {
  std::array<FIXP_DBL, 2 * 32> output = {};
  std::array<FIXP_DBL, LFAC> fac = {};
  std::array<FIXP_LPC, M_LP_FILTER_ORDER> coeff = {};
  fac[0] = FL2FXCONST_DBL(0.25f);

  CFac_CalcFacSignal(output.data(), fac.data(), 0, 32, coeff.data(), 0, 0, 0);

  EXPECT_TRUE(std::any_of(output.begin(), output.end(),
                          [](FIXP_DBL v) { return v != 0; }));
}

TEST(CFacApplyGainsTest, AppliesTcxAndSpectrumDeshapingForModZero) {
  std::array<FIXP_DBL, LFAC> facData = {};
  std::array<FIXP_DBL, LFAC / 4> alfdGains = {};
  const FIXP_DBL tcxGain = FL2FXCONST_DBL(0.5f);

  facData.fill(FL2FXCONST_DBL(0.25f));
  for (size_t i = 0; i < alfdGains.size(); ++i) {
    alfdGains[i] = FL2FXCONST_DBL((static_cast<float>(i) + 1.0f) / 16.0f);
  }

  CFac_ApplyGains(facData.data(), 128, tcxGain, alfdGains.data(), 0);

  const FIXP_DBL facFactor = fMult(FL2FXCONST_DBL(0.5f), tcxGain);
  for (int i = 0; i < 32; ++i) {
    const FIXP_DBL expected =
        fMult(fMult(FL2FXCONST_DBL(0.25f), facFactor), alfdGains[i >> 3]) << 1;
    EXPECT_EQ(facData[i], expected) << "index=" << i;
  }
}

TEST(CFacApplyGainsTest, SelectsDifferentAldfBandsForHigherModValues) {
  std::array<FIXP_DBL, LFAC> facData = {};
  std::array<FIXP_DBL, LFAC / 4> alfdGains = {};

  facData.fill(FL2FXCONST_DBL(0.25f));
  for (size_t i = 0; i < alfdGains.size(); ++i) {
    alfdGains[i] = FL2FXCONST_DBL((static_cast<float>(i) + 1.0f) / 32.0f);
  }

  CFac_ApplyGains(facData.data(), 96, FL2FXCONST_DBL(1.0f), alfdGains.data(), 3);

  const FIXP_DBL facFactor = fMult((FIXP_DBL)0x16a09e66, FL2FXCONST_DBL(1.0f));
  for (int i = 0; i < 24; ++i) {
    const FIXP_DBL expected =
        fMult(fMult(FL2FXCONST_DBL(0.25f), facFactor), alfdGains[i]) << 1;
    EXPECT_EQ(facData[i], expected) << "index=" << i;
  }
}

}  // namespace
