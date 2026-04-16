#include <array>

#include <gtest/gtest.h>

#include "channelinfo.h"
#include "pulsedata.h"

namespace {

struct BitWriter {
  std::array<UCHAR, 4> buffer = {};
  UINT validBits = 0;

  void Write(UINT value, UINT numberOfBits) {
    for (int bit = static_cast<int>(numberOfBits) - 1; bit >= 0; bit--) {
      if ((value & (1U << bit)) != 0) {
        buffer[validBits / 8] |= 1U << (7 - (validBits % 8));
      }
      validBits++;
    }
  }

  FDK_BITSTREAM MakeBitstream() {
    FDK_BITSTREAM bitstream;
    FDKinitBitStream(&bitstream, buffer.data(), buffer.size(), validBits);
    return bitstream;
  }
};

CIcsInfo MakeIcsInfo(BLOCK_TYPE windowSequence, UCHAR maxSfBands) {
  CIcsInfo info = {};
  info.WindowSequence = windowSequence;
  info.MaxSfBands = maxSfBands;
  return info;
}

BitWriter MakeSinglePulsePayload(UINT startBand, UINT offset, UINT amp) {
  BitWriter writer;
  writer.Write(1, 1);
  writer.Write(0, 2);
  writer.Write(startBand, 6);
  writer.Write(offset, 5);
  writer.Write(amp, 4);
  return writer;
}

}  // namespace

TEST(CPulseDataReadTest, ClearsPresenceWhenPulseDataIsAbsent) {
  BitWriter writer;
  writer.Write(0, 1);
  FDK_BITSTREAM bitstream = writer.MakeBitstream();
  CPulseData pulseData = {};
  pulseData.PulseDataPresent = 1;
  const SHORT sfbStartLines[] = {0, 4};
  const CIcsInfo info = MakeIcsInfo(BLOCK_LONG, 2);

  const INT result =
      CPulseData_Read(&bitstream, &pulseData, sfbStartLines, &info, 16);

  EXPECT_EQ(result, 0);
  EXPECT_EQ(pulseData.PulseDataPresent, 0);
}

TEST(CPulseDataReadTest, RejectsPulseDataForShortBlocks) {
  BitWriter writer;
  writer.Write(1, 1);
  FDK_BITSTREAM bitstream = writer.MakeBitstream();
  CPulseData pulseData = {};
  const SHORT sfbStartLines[] = {0, 4};
  const CIcsInfo info = MakeIcsInfo(BLOCK_SHORT, 2);

  const INT result =
      CPulseData_Read(&bitstream, &pulseData, sfbStartLines, &info, 16);

  EXPECT_EQ(result, AAC_DEC_DECODE_FRAME_ERROR);
}

TEST(CPulseDataReadTest, RejectsStartBandOutsideTransmittedBands) {
  BitWriter writer = MakeSinglePulsePayload(2, 0, 0);
  FDK_BITSTREAM bitstream = writer.MakeBitstream();
  CPulseData pulseData = {};
  const SHORT sfbStartLines[] = {0, 4};
  const CIcsInfo info = MakeIcsInfo(BLOCK_LONG, 2);

  const INT result =
      CPulseData_Read(&bitstream, &pulseData, sfbStartLines, &info, 16);

  EXPECT_EQ(result, AAC_DEC_DECODE_FRAME_ERROR);
}

TEST(CPulseDataReadTest, StoresSinglePulseWhenFrameBoundsRemainValid) {
  BitWriter writer = MakeSinglePulsePayload(1, 2, 3);
  FDK_BITSTREAM bitstream = writer.MakeBitstream();
  CPulseData pulseData = {};
  const SHORT sfbStartLines[] = {0, 5, 10};
  const CIcsInfo info = MakeIcsInfo(BLOCK_LONG, 3);

  const INT result =
      CPulseData_Read(&bitstream, &pulseData, sfbStartLines, &info, 16);

  EXPECT_EQ(result, 0);
  EXPECT_EQ(pulseData.PulseDataPresent, 1);
  EXPECT_EQ(pulseData.NumberPulse, 0);
  EXPECT_EQ(pulseData.PulseStartBand, 1);
  EXPECT_EQ(pulseData.PulseOffset[0], 2);
  EXPECT_EQ(pulseData.PulseAmp[0], 3);
}

TEST(CPulseDataReadTest, RejectsPulsePositionOutsideFrame) {
  BitWriter writer = MakeSinglePulsePayload(1, 6, 3);
  FDK_BITSTREAM bitstream = writer.MakeBitstream();
  CPulseData pulseData = {};
  const SHORT sfbStartLines[] = {0, 5, 10};
  const CIcsInfo info = MakeIcsInfo(BLOCK_LONG, 3);

  const INT result =
      CPulseData_Read(&bitstream, &pulseData, sfbStartLines, &info, 10);

  EXPECT_EQ(result, AAC_DEC_DECODE_FRAME_ERROR);
}

TEST(CPulseDataApplyTest, LeavesCoefficientsUnchangedWhenPulseDataIsAbsent) {
  CPulseData pulseData = {};
  const SHORT sfbOffsets[] = {0};
  FIXP_DBL coef[] = {1, 2, 3};

  CPulseData_Apply(&pulseData, sfbOffsets, coef);

  EXPECT_EQ(coef[0], 1);
  EXPECT_EQ(coef[1], 2);
  EXPECT_EQ(coef[2], 3);
}

TEST(CPulseDataApplyTest, AddsAndSubtractsPulseAmplitudesByCoefficientSign) {
  CPulseData pulseData = {};
  pulseData.PulseDataPresent = 1;
  pulseData.NumberPulse = 1;
  pulseData.PulseStartBand = 0;
  pulseData.PulseOffset[0] = 1;
  pulseData.PulseOffset[1] = 2;
  pulseData.PulseAmp[0] = 3;
  pulseData.PulseAmp[1] = 4;
  const SHORT sfbOffsets[] = {0};
  FIXP_DBL coef[] = {0, 10, 0, -5};

  CPulseData_Apply(&pulseData, sfbOffsets, coef);

  EXPECT_EQ(coef[0], 0);
  EXPECT_EQ(coef[1], 13);
  EXPECT_EQ(coef[2], 0);
  EXPECT_EQ(coef[3], -9);
}
