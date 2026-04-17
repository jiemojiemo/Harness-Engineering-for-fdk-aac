#include <array>
#include <initializer_list>
#include <utility>

#include <gtest/gtest.h>

#include "psbitdec.h"
#include "psdec.h"

namespace {

template <size_t N>
FDK_BITSTREAM MakeReader(
    std::array<UCHAR, N>* buffer,
    std::initializer_list<std::pair<UINT, UINT>> bitFields) {
  FDK_BITSTREAM writer;
  FDKinitBitStream(&writer, buffer->data(), buffer->size(), 0, BS_WRITER);
  for (const auto& field : bitFields) {
    FDKwriteBits(&writer, field.first, field.second);
  }

  FDK_BITSTREAM reader;
  FDKinitBitStream(&reader, buffer->data(), buffer->size(),
                   FDKgetValidBits(&writer), BS_READER);
  return reader;
}

TEST(PsBitdecReadPsDataTest, RejectsUnsupportedModesAndClearsPendingPayload) {
  PS_DEC decoder = {};
  std::array<UCHAR, 8> buffer = {};
  FDK_BITSTREAM bitstream =
      MakeReader(&buffer, {{1, 1}, {1, 1}, {6, 3}, {0, 1}, {0, 1}, {0, 1}, {0, 1}, {0, 2}});

  decoder.bsReadSlot = 0;
  decoder.bsLastSlot = 0;
  decoder.bPsDataAvail[0] = ppt_mpeg;

  const unsigned int consumed = ReadPsData(&decoder, &bitstream, 8);

  EXPECT_GT(consumed, 0u);
  EXPECT_EQ(decoder.bPsDataAvail[0], ppt_none);
}

TEST(PsBitdecDecodePsTest, SuppressesProcessingWhenNoFreshPayloadExists) {
  PS_DEC decoder = {};
  PS_DEC_COEFFICIENTS scratch = {};

  decoder.processSlot = 0;
  decoder.psDecodedPrv = 1;
  decoder.bPsDataAvail[0] = ppt_none;
  decoder.bsData[0].mpeg.bPsHeaderValid = 1;

  EXPECT_EQ(DecodePs(&decoder, 0, &scratch), 0);
  EXPECT_EQ(decoder.bsData[0].mpeg.bPsHeaderValid, 0);
  EXPECT_EQ(decoder.bPsDataAvail[0], ppt_none);
}

TEST(PsBitdecDecodePsTest, DerivesFixBordersAndKeepsPreviousParametersWhenNoEnvIsZero) {
  PS_DEC decoder = {};
  PS_DEC_COEFFICIENTS scratch = {};
  MPEG_PS_BS_DATA& bsData = decoder.bsData[0].mpeg;

  decoder.processSlot = 0;
  decoder.noSubSamples = 32;
  decoder.bPsDataAvail[0] = ppt_mpeg;
  bsData.bPsHeaderValid = 1;
  bsData.bEnableIid = 1;
  bsData.bEnableIcc = 1;
  bsData.bFineIidQ = 1;
  bsData.freqResIid = 1;
  bsData.freqResIcc = 1;
  bsData.bFrameClass = 0;
  bsData.noEnv = 0;
  decoder.specificTo.mpeg.bPrevFrameFineIidQ = 0;
  decoder.specificTo.mpeg.prevFreqResIid = 2;
  decoder.specificTo.mpeg.prevFreqResIcc = 2;
  for (int i = 0; i < NO_HI_RES_IID_BINS; ++i) {
    decoder.specificTo.mpeg.aIidPrevFrameIndex[i] = static_cast<SCHAR>(i - 10);
  }
  for (int i = 0; i < NO_HI_RES_ICC_BINS; ++i) {
    decoder.specificTo.mpeg.aIccPrevFrameIndex[i] = static_cast<SCHAR>(i % NO_ICC_STEPS);
  }

  ASSERT_EQ(DecodePs(&decoder, 0, &scratch), 1);

  EXPECT_EQ(bsData.noEnv, 1);
  EXPECT_EQ(bsData.aEnvStartStop[0], 0);
  EXPECT_EQ(bsData.aEnvStartStop[1], 32);
  EXPECT_EQ(bsData.freqResIid, 2);
  EXPECT_EQ(bsData.freqResIcc, 2);
  EXPECT_EQ(bsData.aaIidIndex[0][0], decoder.specificTo.mpeg.aIidPrevFrameIndex[0]);
  EXPECT_EQ(bsData.aaIccIndex[0][0], decoder.specificTo.mpeg.aIccPrevFrameIndex[0]);
  EXPECT_EQ(scratch.aaIidIndexMapped[0][0], (SCHAR)-9);
  EXPECT_EQ(scratch.aaIccIndexMapped[0][0], (SCHAR)0);
  EXPECT_EQ(decoder.bPsDataAvail[0], ppt_none);
}

TEST(PsBitdecDecodePsTest, ExtendsAndMonotonicallyClampsVariableBorders) {
  PS_DEC decoder = {};
  PS_DEC_COEFFICIENTS scratch = {};
  MPEG_PS_BS_DATA& bsData = decoder.bsData[0].mpeg;

  decoder.processSlot = 0;
  decoder.noSubSamples = 32;
  decoder.bPsDataAvail[0] = ppt_mpeg;
  bsData.bPsHeaderValid = 1;
  bsData.bEnableIid = 0;
  bsData.bEnableIcc = 0;
  bsData.bFrameClass = 1;
  bsData.noEnv = 3;
  bsData.aEnvStartStop[1] = 31;
  bsData.aEnvStartStop[2] = 1;
  bsData.aEnvStartStop[3] = 10;

  ASSERT_EQ(DecodePs(&decoder, 0, &scratch), 1);

  EXPECT_EQ(bsData.noEnv, 4);
  EXPECT_EQ(bsData.aEnvStartStop[0], 0);
  EXPECT_EQ(bsData.aEnvStartStop[1], 29);
  EXPECT_EQ(bsData.aEnvStartStop[2], 30);
  EXPECT_EQ(bsData.aEnvStartStop[3], 31);
  EXPECT_EQ(bsData.aEnvStartStop[4], 32);
  EXPECT_EQ(scratch.aaIidIndexMapped[0][0], 0);
  EXPECT_EQ(scratch.aaIccIndexMapped[0][0], 0);
}

}  // namespace
