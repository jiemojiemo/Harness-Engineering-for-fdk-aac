#include <algorithm>
#include <array>

#include <gtest/gtest.h>

#include "block.h"

namespace {

FDK_BITSTREAM MakeReader(std::array<UCHAR, 8> *buffer, UINT validBits) {
  FDK_BITSTREAM reader;
  FDKinitBitStream(&reader, buffer->data(), buffer->size(), validBits);
  return reader;
}

FDK_BITSTREAM MakeWriter(std::array<UCHAR, 8> *buffer) {
  FDK_BITSTREAM writer;
  FDKinitBitStream(&writer, buffer->data(), buffer->size(), 0, BS_WRITER);
  return writer;
}

FDK_BITSTREAM MakeBitstreamWithBits(std::array<UCHAR, 8> *buffer, UINT value,
                                    UINT nbits) {
  FDK_BITSTREAM writer = MakeWriter(buffer);
  FDKwriteBits(&writer, value, nbits);
  return MakeReader(buffer, FDKgetValidBits(&writer));
}

USHORT Leaf(UINT value) { return static_cast<USHORT>((value << 2) | 1); }

SamplingRateInfo MakeSamplingRateInfo(const SHORT *bandOffsets, UCHAR bands) {
  SamplingRateInfo info = {};
  info.ScaleFactorBands_Long = bandOffsets;
  info.NumberOfScaleFactorBands_Long = bands;
  return info;
}

CIcsInfo MakeLongWindowIcsInfo(UCHAR maxSfb) {
  CIcsInfo ics = {};
  ics.WindowSequence = BLOCK_LONG;
  ics.WindowGroups = 1;
  ics.WindowGroupLength[0] = 1;
  ics.MaxSfBands = maxSfb;
  return ics;
}

}  // namespace

TEST(CPnsResetDataTest, ClearsPnsStateAndInterChannelCorrelation) {
  CPnsData pnsData = {};
  CPnsInterChannelData interChannelData = {};
  std::fill(std::begin(pnsData.pnsUsed), std::end(pnsData.pnsUsed), 0xFF);
  std::fill(std::begin(interChannelData.correlated),
            std::end(interChannelData.correlated), 0xFF);
  pnsData.PnsActive = 1;
  pnsData.CurrentEnergy = 12;

  CPns_ResetData(&pnsData, &interChannelData);

  EXPECT_EQ(pnsData.pPnsInterChannelData, &interChannelData);
  EXPECT_EQ(pnsData.PnsActive, 0);
  EXPECT_EQ(pnsData.CurrentEnergy, 0);
  EXPECT_TRUE(std::all_of(std::begin(pnsData.pnsUsed),
                          std::end(pnsData.pnsUsed),
                          [](UCHAR value) { return value == 0; }));
  EXPECT_TRUE(std::all_of(std::begin(interChannelData.correlated),
                          std::end(interChannelData.correlated),
                          [](UCHAR value) { return value == 0; }));
}

TEST(CPnsUpdateNoiseStateTest, StoresSharedSeedPointers) {
  CPnsData pnsData = {};
  INT currentSeed = 17;
  std::array<INT, NO_OFBANDS> randomSeed = {};

  CPns_UpdateNoiseState(&pnsData, &currentSeed, randomSeed.data());

  EXPECT_EQ(pnsData.currentSeed, &currentSeed);
  EXPECT_EQ(pnsData.randomSeed, randomSeed.data());
}

TEST(CPnsIsPnsUsedTest, ReturnsOnlyTheLowUsageBitForGroupAndBand) {
  CPnsData pnsData = {};

  pnsData.pnsUsed[1 * 16 + 3] = 2;
  EXPECT_EQ(CPns_IsPnsUsed(&pnsData, 1, 3), 0);

  pnsData.pnsUsed[1 * 16 + 3] = 3;
  EXPECT_EQ(CPns_IsPnsUsed(&pnsData, 1, 3), 1);
}

TEST(CPnsSetCorrelationTest, StoresInPhaseAndOutOfPhaseCorrelationFlags) {
  CPnsInterChannelData interChannelData = {};
  CPnsData pnsData = {};
  pnsData.pPnsInterChannelData = &interChannelData;

  CPns_SetCorrelation(&pnsData, 0, 2, 0);
  CPns_SetCorrelation(&pnsData, 1, 3, 1);

  EXPECT_EQ(interChannelData.correlated[2], 1);
  EXPECT_EQ(interChannelData.correlated[1 * 16 + 3], 3);
}

TEST(CPnsReadTest, ReadsInitialNoiseEnergyAndMarksBandUsed) {
  CPnsData pnsData = {};
  std::array<SHORT, NO_OFBANDS> scaleFactor = {};
  std::array<UCHAR, 8> buffer = {};
  FDK_BITSTREAM bitstream = MakeBitstreamWithBits(&buffer, 300, 9);

  CPns_Read(&pnsData, &bitstream, nullptr, scaleFactor.data(), 100, 2, 1);

  EXPECT_EQ(pnsData.PnsActive, 1);
  EXPECT_EQ(pnsData.CurrentEnergy, 54);
  EXPECT_EQ(scaleFactor[1 * 16 + 2], 54);
  EXPECT_EQ(pnsData.pnsUsed[1 * 16 + 2], 1);
}

TEST(CPnsReadTest, ReadsDeltaNoiseEnergyForActivePnsData) {
  CPnsData pnsData = {};
  pnsData.PnsActive = 1;
  pnsData.CurrentEnergy = 10;
  std::array<SHORT, NO_OFBANDS> scaleFactor = {};
  USHORT codeBook[][HuffmanEntries] = {
      {Leaf(65), Leaf(0), Leaf(0), Leaf(0)},
  };
  CodeBookDescription description = {codeBook, 1, 0, 0};
  std::array<UCHAR, 8> buffer = {};
  FDK_BITSTREAM bitstream = MakeBitstreamWithBits(&buffer, 0, 2);

  CPns_Read(&pnsData, &bitstream, &description, scaleFactor.data(), 100, 4, 0);

  EXPECT_EQ(pnsData.CurrentEnergy, 15);
  EXPECT_EQ(scaleFactor[4], 15);
  EXPECT_EQ(pnsData.pnsUsed[4], 1);
}

TEST(CPnsApplyTest, LeavesSpectrumUnchangedWhenPnsIsInactive) {
  CPnsData pnsData = {};
  std::array<FIXP_DBL, 4> spectrum = {1, 2, 3, 4};

  CPns_Apply(&pnsData, nullptr, spectrum.data(), nullptr, nullptr, nullptr, 4, 0);

  EXPECT_EQ(spectrum, (std::array<FIXP_DBL, 4>{1, 2, 3, 4}));
}

TEST(CPnsApplyTest, GeneratesNoiseFromCurrentSeedForUncorrelatedBand) {
  const std::array<SHORT, 3> bandOffsets = {0, 2, 4};
  SamplingRateInfo samplingRateInfo =
      MakeSamplingRateInfo(bandOffsets.data(), 2);
  CIcsInfo icsInfo = MakeLongWindowIcsInfo(2);
  CPnsInterChannelData interChannelData = {};
  CPnsData pnsData = {};
  pnsData.pPnsInterChannelData = &interChannelData;
  pnsData.PnsActive = 1;
  pnsData.pnsUsed[0] = 1;
  INT currentSeed = 17;
  std::array<INT, NO_OFBANDS> randomSeed = {};
  CPns_UpdateNoiseState(&pnsData, &currentSeed, randomSeed.data());
  std::array<FIXP_DBL, 4> spectrum = {};
  std::array<SHORT, 1> specScale = {0};
  std::array<SHORT, NO_OFBANDS> scaleFactor = {};

  CPns_Apply(&pnsData, &icsInfo, spectrum.data(), specScale.data(),
             scaleFactor.data(), &samplingRateInfo, spectrum.size(), 0);

  EXPECT_NE(spectrum[0], (FIXP_DBL)0);
  EXPECT_NE(spectrum[1], (FIXP_DBL)0);
  EXPECT_EQ(spectrum[2], (FIXP_DBL)0);
  EXPECT_EQ(spectrum[3], (FIXP_DBL)0);
  EXPECT_EQ(randomSeed[0], 17);
  EXPECT_NE(currentSeed, 17);
}

TEST(CPnsApplyTest, UsesStoredRandomSeedForCorrelatedBand) {
  const std::array<SHORT, 3> bandOffsets = {0, 2, 4};
  SamplingRateInfo samplingRateInfo =
      MakeSamplingRateInfo(bandOffsets.data(), 2);
  CIcsInfo icsInfo = MakeLongWindowIcsInfo(2);
  CPnsInterChannelData interChannelData = {};
  CPnsData pnsData = {};
  pnsData.pPnsInterChannelData = &interChannelData;
  pnsData.PnsActive = 1;
  pnsData.pnsUsed[0] = 1;
  pnsData.pnsUsed[1] = 1;
  CPns_SetCorrelation(&pnsData, 0, 0, 1);
  INT currentSeed = 23;
  std::array<INT, NO_OFBANDS> randomSeed = {};
  randomSeed[0] = 31;
  CPns_UpdateNoiseState(&pnsData, &currentSeed, randomSeed.data());
  std::array<FIXP_DBL, 4> spectrum = {};
  std::array<SHORT, 1> specScale = {64};
  std::array<SHORT, NO_OFBANDS> scaleFactor = {};

  CPns_Apply(&pnsData, &icsInfo, spectrum.data(), specScale.data(),
             scaleFactor.data(), &samplingRateInfo, spectrum.size(), 1);

  EXPECT_NE(spectrum[0], (FIXP_DBL)0);
  EXPECT_NE(spectrum[1], (FIXP_DBL)0);
  EXPECT_NE(randomSeed[0], 31);
  EXPECT_EQ(randomSeed[1], 23);
  EXPECT_NE(currentSeed, 23);
}
