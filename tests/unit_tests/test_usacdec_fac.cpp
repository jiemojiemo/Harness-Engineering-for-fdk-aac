#include <algorithm>
#include <array>

#include <gtest/gtest.h>

#include "usacdec_const.h"
#include "usacdec_fac.h"

namespace {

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
