#include <algorithm>
#include <cstring>

#include <gtest/gtest.h>

#include "env_est.h"
#include "fram_gen.h"
#include "sbrenc_ram.h"

#define FDKsbrEnc_CreateExtractSbrEnvelope \
  FDKsbrEnc_CreateExtractSbrEnvelope_for_test
#define FDKsbrEnc_InitExtractSbrEnvelope \
  FDKsbrEnc_InitExtractSbrEnvelope_for_test
#define FDKsbrEnc_deleteExtractSbrEnvelope \
  FDKsbrEnc_deleteExtractSbrEnvelope_for_test
#define FDKsbrEnc_extractSbrEnvelope1 FDKsbrEnc_extractSbrEnvelope1_for_test
#define FDKsbrEnc_extractSbrEnvelope2 FDKsbrEnc_extractSbrEnvelope2_for_test
#define FDKsbrEnc_GetEnvEstDelay FDKsbrEnc_GetEnvEstDelay_for_test
void FDKsbrEnc_deleteExtractSbrEnvelope_for_test(
    HANDLE_SBR_EXTRACT_ENVELOPE hSbrCut);
#include "../../libSBRenc/src/env_est.cpp"
#undef FDKsbrEnc_CreateExtractSbrEnvelope
#undef FDKsbrEnc_InitExtractSbrEnvelope
#undef FDKsbrEnc_deleteExtractSbrEnvelope
#undef FDKsbrEnc_extractSbrEnvelope1
#undef FDKsbrEnc_extractSbrEnvelope2
#undef FDKsbrEnc_GetEnvEstDelay

namespace {

struct QmfBuffers {
  std::array<std::array<FIXP_DBL, 64>, 16> real = {};
  std::array<std::array<FIXP_DBL, 64>, 16> imag = {};
  std::array<std::array<FIXP_DBL, 64>, 16> energy = {};
  std::array<FIXP_DBL*, 16> realPtrs = {};
  std::array<FIXP_DBL*, 16> imagPtrs = {};
  std::array<FIXP_DBL*, 16> energyPtrs = {};

  QmfBuffers() {
    for (size_t row = 0; row < realPtrs.size(); ++row) {
      realPtrs[row] = real[row].data();
      imagPtrs[row] = imag[row].data();
      energyPtrs[row] = energy[row].data();
    }
  }

  void Fill(INT cols, INT bands) {
    for (INT col = 0; col < cols; ++col) {
      for (INT band = 0; band < bands; ++band) {
        real[col][band] = static_cast<FIXP_DBL>((band + 1) << 18);
        imag[col][band] = static_cast<FIXP_DBL>((col + 1) << 17);
      }
    }
  }
};

class ExtractSbrEnvelopeTest : public ::testing::Test {
 protected:
  SBR_EXTRACT_ENVELOPE extractor = {};
  FIXP_DBL* dynamicRamStorage = nullptr;
  UCHAR* dynamicRam = nullptr;

  void SetUp() override {
    dynamicRamStorage = GetRam_SbrDynamic_RAM();
    ASSERT_NE(dynamicRamStorage, nullptr);
    dynamicRam = reinterpret_cast<UCHAR*>(dynamicRamStorage);
    std::memset(dynamicRam, 0x5A, SBR_ENC_DYN_RAM_SIZE);
  }

  void TearDown() override {
    FDKsbrEnc_deleteExtractSbrEnvelope(&extractor);
    FreeRam_SbrDynamic_RAM(&dynamicRamStorage);
    dynamicRam = nullptr;
  }

  void Create(INT channel = 0, INT chInEl = 1) {
    ASSERT_EQ(
        FDKsbrEnc_CreateExtractSbrEnvelope(&extractor, channel, chInEl, dynamicRam),
        0);
  }
};

TEST_F(ExtractSbrEnvelopeTest,
       CreateExtractSbrEnvelopeAssignsStaticAndDynamicBuffers) {
  Create(1, 2);

  ASSERT_NE(extractor.p_YBuffer, nullptr);
  EXPECT_EQ(extractor.YBuffer[0], extractor.p_YBuffer);
  EXPECT_EQ(extractor.YBuffer[15], extractor.p_YBuffer + 15 * 64);

  FIXP_DBL* dynamicYBuffer = GetRam_Sbr_envYBuffer(2, dynamicRam);
  EXPECT_EQ(extractor.YBuffer[16], dynamicYBuffer);
  EXPECT_EQ(extractor.YBuffer[31], dynamicYBuffer + 15 * 64);

  FIXP_DBL* rBuffer = GetRam_Sbr_envRBuffer(0, dynamicRam);
  FIXP_DBL* iBuffer = GetRam_Sbr_envIBuffer(0, dynamicRam);
  EXPECT_EQ(extractor.rBuffer[0], rBuffer);
  EXPECT_EQ(extractor.rBuffer[31], rBuffer + 31 * 64);
  EXPECT_EQ(extractor.iBuffer[0], iBuffer);
  EXPECT_EQ(extractor.iBuffer[31], iBuffer + 31 * 64);
}

TEST_F(ExtractSbrEnvelopeTest,
       InitExtractSbrEnvelopeUsesTransientOffsetForRegularSyntax) {
  Create();

  ASSERT_EQ(FDKsbrEnc_InitExtractSbrEnvelope(&extractor, 8, 6, 2, 16, 1, 3, 0, 1,
                                             dynamicRam, 0),
            0);

  EXPECT_EQ(extractor.YBufferWriteOffset, 3);
  EXPECT_EQ(extractor.YBufferSzShift, 0);
  EXPECT_EQ(extractor.rBufferReadOffset, 0);
  EXPECT_EQ(extractor.no_cols, 8);
  EXPECT_EQ(extractor.no_rows, 6);
  EXPECT_EQ(extractor.start_index, 2);
  EXPECT_EQ(extractor.time_slots, 16);
  EXPECT_EQ(extractor.time_step, 1);
  EXPECT_EQ(extractor.pre_transient_info[0], 0);
  EXPECT_EQ(extractor.pre_transient_info[1], 0);
}

TEST_F(ExtractSbrEnvelopeTest,
       InitExtractSbrEnvelopeClearsStateAndAppliesLowDelayOffset) {
  Create();

  for (int i = 0; i < 7; ++i) {
    std::fill_n(extractor.YBuffer[i], 64, (FIXP_DBL)1);
  }
  for (int i = 0; i < 10; ++i) {
    std::fill_n(extractor.rBuffer[i], 64, (FIXP_DBL)2);
    std::fill_n(extractor.iBuffer[i], 64, (FIXP_DBL)3);
  }
  std::fill_n(extractor.envelopeCompensation, MAX_FREQ_COEFFS, (UCHAR)4);
  extractor.pre_transient_info[0] = 5;
  extractor.pre_transient_info[1] = 6;
  extractor.YBufferScale[0] = 7;
  extractor.YBufferScale[1] = 8;

  ASSERT_EQ(FDKsbrEnc_InitExtractSbrEnvelope(&extractor, 10, 6, 1, 15, 2, 9, 1, 1,
                                             dynamicRam, SBR_SYNTAX_LOW_DELAY),
            0);

  EXPECT_EQ(extractor.YBufferSzShift, 1);
  EXPECT_EQ(extractor.YBufferWriteOffset,
            ((10 >> 1) + TRANSIENT_OFFSET_LD * 2) >> 1);
  EXPECT_EQ(extractor.pre_transient_info[0], 0);
  EXPECT_EQ(extractor.pre_transient_info[1], 0);
  EXPECT_EQ(extractor.YBufferScale[0], FRACT_BITS - 1);
  EXPECT_EQ(extractor.YBufferScale[1], FRACT_BITS - 1);
  EXPECT_EQ(extractor.YBuffer[0][0], (FIXP_DBL)0);
  EXPECT_EQ(extractor.YBuffer[6][63], (FIXP_DBL)0);
  EXPECT_EQ(extractor.rBuffer[0][0], (FIXP_DBL)0);
  EXPECT_EQ(extractor.iBuffer[9][63], (FIXP_DBL)0);
  EXPECT_EQ(extractor.envelopeCompensation[0], (UCHAR)0);
  EXPECT_EQ(extractor.envelopeCompensation[MAX_FREQ_COEFFS - 1], (UCHAR)0);
}

TEST_F(ExtractSbrEnvelopeTest,
       InitExtractSbrEnvelopePreservesScalesWhenStateInitIsSkipped) {
  Create();

  extractor.YBufferScale[0] = 3;
  extractor.YBufferScale[1] = 7;
  extractor.YBuffer[0][0] = (FIXP_DBL)9;
  extractor.rBuffer[0][0] = (FIXP_DBL)10;
  extractor.iBuffer[0][0] = (FIXP_DBL)11;
  extractor.envelopeCompensation[0] = 12;

  ASSERT_EQ(FDKsbrEnc_InitExtractSbrEnvelope(&extractor, 8, 4, 0, 16, 1, 2, 0, 1,
                                             dynamicRam, 0),
            0);

  EXPECT_EQ(extractor.YBufferScale[0], 3);
  EXPECT_EQ(extractor.YBufferScale[1], 7);
  EXPECT_EQ(extractor.YBuffer[0][0], (FIXP_DBL)9);
  EXPECT_EQ(extractor.rBuffer[0][0], (FIXP_DBL)0);
  EXPECT_EQ(extractor.iBuffer[0][0], (FIXP_DBL)0);
  EXPECT_EQ(extractor.envelopeCompensation[0], (UCHAR)0);
}

TEST_F(ExtractSbrEnvelopeTest,
       DeleteExtractSbrEnvelopeHandlesNullAndClearsOwnedPointer) {
  EXPECT_NO_FATAL_FAILURE(FDKsbrEnc_deleteExtractSbrEnvelope(nullptr));

  Create();
  ASSERT_NE(extractor.p_YBuffer, nullptr);

  FDKsbrEnc_deleteExtractSbrEnvelope(&extractor);

  EXPECT_EQ(extractor.p_YBuffer, nullptr);
}

TEST(ExtractSbrEnvelopeHelpersTest, GetEnvEstDelayUsesWriteAndReadOffsets) {
  SBR_EXTRACT_ENVELOPE extractor = {};
  extractor.no_rows = 6;
  extractor.YBufferWriteOffset = 4;
  extractor.rBufferReadOffset = 1;

  EXPECT_EQ(FDKsbrEnc_GetEnvEstDelay(&extractor), 42);
}

TEST(EnvEstTonalityTest, SelectsHighestEnergyBandsForFifteenAndSixteenSlots) {
  QmfBuffers quota;
  QmfBuffers energies;

  for (INT row = 0; row < 16; ++row) {
    for (INT band = 0; band < 16; ++band) {
      quota.real[row][band] = static_cast<FIXP_DBL>((row + band + 1) << 20);
      energies.real[row][band] = static_cast<FIXP_DBL>((band + 1) << 19);
    }
  }
  energies.real[15][2] = static_cast<FIXP_DBL>(1 << 28);

  const FIXP_DBL tonality15 =
      FDKsbrEnc_GetTonality(quota.realPtrs.data(), 2, 1,
                            energies.realPtrs.data(), 2, 12, 15);
  const FIXP_DBL tonality16 =
      FDKsbrEnc_GetTonality(quota.realPtrs.data(), 2, 1,
                            energies.realPtrs.data(), 2, 12, 16);

  EXPECT_GT(tonality15, 0);
  EXPECT_GT(tonality16, 0);
  EXPECT_NE(tonality15, tonality16);
}

TEST(EnvEstEnergyTest, CalculatesGroupedAndFullQmfEnergy) {
  QmfBuffers grouped;
  grouped.Fill(4, 6);
  INT qmfScale = 0;
  INT energyScale = 0;

  FDKsbrEnc_getEnergyFromCplxQmfData(grouped.energyPtrs.data(),
                                     grouped.realPtrs.data(),
                                     grouped.imagPtrs.data(), 6, 4, &qmfScale,
                                     &energyScale);

  EXPECT_NE(grouped.energy[0][0], 0);
  EXPECT_GE(qmfScale, 0);
  EXPECT_GT(energyScale, 0);
  EXPECT_NE(grouped.real[0][0], static_cast<FIXP_DBL>(1 << 18));

  QmfBuffers full;
  full.Fill(5, 5);
  qmfScale = 0;
  energyScale = 0;

  FDKsbrEnc_getEnergyFromCplxQmfDataFull(full.energyPtrs.data(),
                                         full.realPtrs.data(),
                                         full.imagPtrs.data(), 5, 5, &qmfScale,
                                         &energyScale);

  EXPECT_NE(full.energy[4][4], 0);
  EXPECT_GE(qmfScale, 0);
  EXPECT_GT(energyScale, 0);
}

TEST(EnvEstQuantizationTest, MapsPanoramaAndNoiseLevels) {
  INT quantError = 0;

  EXPECT_EQ(mapPanorama(7, 1, &quantError), 20);
  EXPECT_EQ(quantError, 1);
  EXPECT_EQ(mapPanorama(-7, 1, &quantError), 4);
  EXPECT_EQ(quantError, 1);
  EXPECT_EQ(mapPanorama(7, 0, &quantError), 30);

  std::array<FIXP_DBL, MAX_NUM_NOISE_VALUES> noise = {};
  std::array<SCHAR, MAX_NUM_NOISE_VALUES> quantized = {};
  noise[0] = FL2FXCONST_DBL(0.5f);
  noise[1] = FL2FXCONST_DBL(0.0f);

  sbrNoiseFloorLevelsQuantisation(quantized.data(), noise.data(), 0);

  EXPECT_EQ(quantized[0], 30);
  EXPECT_EQ(quantized[1], 0);

  sbrNoiseFloorLevelsQuantisation(quantized.data(), noise.data(), 1);

  EXPECT_EQ(quantized[0], 24);
}

TEST(EnvEstNoiseFloorTest, CouplesAllSignCombinations) {
  std::array<FIXP_DBL, MAX_NUM_NOISE_VALUES> left = {};
  std::array<FIXP_DBL, MAX_NUM_NOISE_VALUES> right = {};
  const FIXP_DBL delta = FL2FXCONST_DBL(0.01f);

  left[0] = NOISE_FLOOR_OFFSET_64 + delta;
  right[0] = NOISE_FLOOR_OFFSET_64 + delta;
  left[1] = NOISE_FLOOR_OFFSET_64 - delta;
  right[1] = NOISE_FLOOR_OFFSET_64 - delta;
  left[2] = NOISE_FLOOR_OFFSET_64 + delta;
  right[2] = NOISE_FLOOR_OFFSET_64 - delta;
  left[3] = NOISE_FLOOR_OFFSET_64 - delta;
  right[3] = NOISE_FLOOR_OFFSET_64 + delta;
  const auto beforeLeft = left;
  const auto beforeRight = right;

  coupleNoiseFloor(left.data(), right.data());

  for (INT i = 0; i < 4; ++i) {
    EXPECT_NE(left[i], beforeLeft[i]);
    EXPECT_NE(right[i], beforeRight[i]);
  }
}

TEST(EnvEstEnergyLoweringTest, HandlesEmptyBandsAndHarmonicCompensation) {
  QmfBuffers buffers;
  for (INT row = 0; row < 4; ++row) {
    for (INT band = 0; band < 4; ++band) {
      buffers.energy[row][band] = static_cast<FIXP_DBL>((row + band + 1) << 20);
    }
  }

  EXPECT_EQ(getEnvSfbEnergy(2, 2, 0, 4, 2, buffers.energyPtrs.data(), 0, 1, 2),
            0);
  EXPECT_GT(getEnvSfbEnergy(1, 4, 0, 4, 2, buffers.energyPtrs.data(), 0, 1, 2),
            0);
  EXPECT_GT(getEnvSfbEnergy(1, 4, 0, 4, 2, buffers.energyPtrs.data(), 1, 1, 2),
            0);

  const FIXP_DBL nrg = static_cast<FIXP_DBL>(1 << 26);
  EXPECT_EQ(mhLoweringEnergy(nrg, 1), nrg);
  EXPECT_EQ(mhLoweringEnergy(nrg, 2), nrg >> 1);
  EXPECT_LT(mhLoweringEnergy(nrg, 4), nrg);

  EXPECT_EQ(nmhLoweringEnergy(0, nrg, 0, 3), 0);
  EXPECT_LE(nmhLoweringEnergy(nrg, nrg >> 2, 0, 3), nrg);
}

}  // namespace
