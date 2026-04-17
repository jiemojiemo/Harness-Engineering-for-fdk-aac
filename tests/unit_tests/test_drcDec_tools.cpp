#include <array>

#include <gtest/gtest.h>

#include "../../libDRCdec/src/drcDecoder.h"
#include "../../libDRCdec/src/drcDec_tools.h"

namespace {

TEST(DrcDecToolsTest, GetDeltaTminRejectsRatesBelowOneKilohertz) {
  EXPECT_EQ(getDeltaTmin(999), DE_NOT_OK);
}

TEST(DrcDecToolsTest, GetDeltaTminRoundsHalfMillisecondAndReturnsNextPowerOfTwo) {
  EXPECT_EQ(getDeltaTmin(1000), 2);
  EXPECT_EQ(getDeltaTmin(48000), 32);
}

TEST(DrcDecToolsTest, SelectHelpersReturnMatchingEntriesOrNull) {
  UNI_DRC_CONFIG config{};
  config.drcCoefficientsUniDrcCount = 2;
  config.drcCoefficientsUniDrc[0].drcLocation = LOCATION_SELECTED;
  config.drcCoefficientsUniDrc[1].drcLocation = LOCATION_MP4_DYN_RANGE_INFO;
  config.drcInstructionsCountInclVirtual = 2;
  config.drcInstructionsUniDrc[0].drcSetId = 3;
  config.drcInstructionsUniDrc[1].drcSetId = 7;
  config.downmixInstructionsCount = 2;
  config.downmixInstructions[0].downmixId = 1;
  config.downmixInstructions[1].downmixId = 4;

  EXPECT_EQ(selectDrcCoefficients(&config, LOCATION_SELECTED),
            &config.drcCoefficientsUniDrc[0]);
  EXPECT_EQ(selectDrcCoefficients(&config, LOCATION_MP4_DYN_RANGE_INFO),
            &config.drcCoefficientsUniDrc[1]);
  EXPECT_EQ(selectDrcCoefficients(&config, 99), nullptr);

  EXPECT_EQ(selectDrcInstructions(&config, 7), &config.drcInstructionsUniDrc[1]);
  EXPECT_EQ(selectDrcInstructions(&config, 11), nullptr);

  EXPECT_EQ(selectDownmixInstructions(&config, 4), &config.downmixInstructions[1]);
  EXPECT_EQ(selectDownmixInstructions(&config, 9), nullptr);
}

TEST(DrcDecToolsTest, DeriveChannelGroupsGroupsChannelsWithoutDucking) {
  const std::array<SCHAR, 4> gainSetIndex = {2, 2, -1, 5};
  const std::array<DUCKING_MODIFICATION, 4> ducking = {};
  UCHAR nGroups = 0;
  std::array<SCHAR, 8> uniqueIndex{};
  std::array<SCHAR, 4> groupForChannel{};
  std::array<DUCKING_MODIFICATION, 8> groupDucking{};

  EXPECT_EQ(deriveDrcChannelGroups(0, gainSetIndex.size(), gainSetIndex.data(),
                                   ducking.data(), &nGroups, uniqueIndex.data(),
                                   groupForChannel.data(), groupDucking.data()),
            DE_OK);
  EXPECT_EQ(nGroups, 2);
  EXPECT_EQ(uniqueIndex[0], 2);
  EXPECT_EQ(uniqueIndex[1], 5);
  EXPECT_EQ(groupForChannel[0], 0);
  EXPECT_EQ(groupForChannel[1], 0);
  EXPECT_EQ(groupForChannel[2], -1);
  EXPECT_EQ(groupForChannel[3], 1);
}

TEST(DrcDecToolsTest, DeriveChannelGroupsUsesScalingBucketsForDuckOther) {
  std::array<SCHAR, 4> gainSetIndex = {-1, -1, 3, -1};
  std::array<DUCKING_MODIFICATION, 4> ducking = {};
  ducking[0].duckingScaling = FL2FXCONST_SGL(0.5f / (float)(1 << 2));
  ducking[1].duckingScaling = FL2FXCONST_SGL(0.5f / (float)(1 << 2));
  ducking[2].duckingScaling = FL2FXCONST_SGL(1.0f / (float)(1 << 2));
  ducking[3].duckingScaling = FL2FXCONST_SGL(0.25f / (float)(1 << 2));
  UCHAR nGroups = 0;
  std::array<SCHAR, 8> uniqueIndex{};
  std::array<SCHAR, 4> groupForChannel{};
  std::array<DUCKING_MODIFICATION, 8> groupDucking{};

  EXPECT_EQ(deriveDrcChannelGroups(EB_DUCK_OTHER, gainSetIndex.size(),
                                   gainSetIndex.data(), ducking.data(), &nGroups,
                                   uniqueIndex.data(), groupForChannel.data(),
                                   groupDucking.data()),
            DE_OK);
  EXPECT_EQ(nGroups, 2);
  EXPECT_EQ(uniqueIndex[0], 3);
  EXPECT_EQ(uniqueIndex[1], 3);
  EXPECT_EQ(groupForChannel[0], 0);
  EXPECT_EQ(groupForChannel[1], 0);
  EXPECT_EQ(groupForChannel[2], -1);
  EXPECT_EQ(groupForChannel[3], 1);
  EXPECT_EQ(groupDucking[0].duckingScalingPresent, 1);
  EXPECT_EQ(groupDucking[1].duckingScalingPresent, 1);
}

TEST(DrcDecToolsTest, DeriveChannelGroupsRejectsDuckOtherWithoutSequenceOrWithMismatch) {
  std::array<DUCKING_MODIFICATION, 3> ducking = {};
  UCHAR nGroups = 0;
  std::array<SCHAR, 8> uniqueIndex{};
  std::array<SCHAR, 3> groupForChannel{};
  std::array<DUCKING_MODIFICATION, 8> groupDucking{};

  {
    const std::array<SCHAR, 3> gainSetIndex = {-1, -1, -1};
    EXPECT_EQ(deriveDrcChannelGroups(EB_DUCK_OTHER, gainSetIndex.size(),
                                     gainSetIndex.data(), ducking.data(), &nGroups,
                                     uniqueIndex.data(), groupForChannel.data(),
                                     groupDucking.data()),
              DE_NOT_OK);
  }

  {
    const std::array<SCHAR, 3> gainSetIndex = {-1, 2, 4};
    EXPECT_EQ(deriveDrcChannelGroups(EB_DUCK_OTHER, gainSetIndex.size(),
                                     gainSetIndex.data(), ducking.data(), &nGroups,
                                     uniqueIndex.data(), groupForChannel.data(),
                                     groupDucking.data()),
              DE_NOT_OK);
  }
}

TEST(DrcDecToolsTest, DeriveChannelGroupsRejectsTooManyChannels) {
  std::array<SCHAR, 9> gainSetIndex{};
  std::array<DUCKING_MODIFICATION, 9> ducking{};
  UCHAR nGroups = 0;
  std::array<SCHAR, 8> uniqueIndex{};
  std::array<SCHAR, 9> groupForChannel{};
  std::array<DUCKING_MODIFICATION, 8> groupDucking{};

  EXPECT_EQ(deriveDrcChannelGroups(0, gainSetIndex.size(), gainSetIndex.data(),
                                   ducking.data(), &nGroups, uniqueIndex.data(),
                                   groupForChannel.data(), groupDucking.data()),
            DE_MEMORY_ERROR);
}

TEST(DrcDecToolsTest, BitstreamContainsMultibandDrcChecksMatchingDownmixAndBandCount) {
  UNI_DRC_CONFIG config{};
  config.drcCoefficientsUniDrcCount = 1;
  config.drcCoefficientsUniDrc[0].drcLocation = LOCATION_SELECTED;
  config.drcCoefficientsUniDrc[0].gainSet[2].bandCount = 2;
  config.drcCoefficientsUniDrc[0].gainSet[3].bandCount = 1;
  config.drcInstructionsUniDrcCount = 2;

  auto& first = config.drcInstructionsUniDrc[0];
  first.downmixIdCount = 1;
  first.downmixId[0] = 7;
  first.nDrcChannelGroups = 1;
  first.gainSetIndexForChannelGroup[0] = 3;

  auto& second = config.drcInstructionsUniDrc[1];
  second.downmixIdCount = 1;
  second.downmixId[0] = 9;
  second.nDrcChannelGroups = 1;
  second.gainSetIndexForChannelGroup[0] = 2;

  EXPECT_EQ(bitstreamContainsMultibandDrc(&config, 7), 0);
  EXPECT_EQ(bitstreamContainsMultibandDrc(&config, 9), 1);

  config.drcCoefficientsUniDrc[0].drcLocation = LOCATION_MP4_DYN_RANGE_INFO;
  EXPECT_EQ(bitstreamContainsMultibandDrc(&config, 9), 0);
}

TEST(DrcDecToolsTest, GetDownmixOffsetUsesDefaultOrComputedOffsets) {
  DOWNMIX_INSTRUCTIONS downmix{};
  downmix.targetChannelCount = 2;
  downmix.bsDownmixOffset = 0;

  const FIXP_DBL defaultOffset = FL2FXCONST_DBL(1.0f / (1 << 1));
  EXPECT_EQ(getDownmixOffset(&downmix, 6), defaultOffset);

  downmix.bsDownmixOffset = 1;
  EXPECT_EQ(getDownmixOffset(&downmix, 2), defaultOffset);

  const FIXP_DBL computed = getDownmixOffset(&downmix, 6);
  EXPECT_NE(computed, defaultOffset);

  downmix.bsDownmixOffset = 2;
  EXPECT_NE(getDownmixOffset(&downmix, 6), computed);
}

}  // namespace
