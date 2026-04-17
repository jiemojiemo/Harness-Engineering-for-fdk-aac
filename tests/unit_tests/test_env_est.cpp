#include <algorithm>
#include <cstring>

#include <gtest/gtest.h>

#include "env_est.h"
#include "fram_gen.h"
#include "sbrenc_ram.h"

namespace {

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

}  // namespace
