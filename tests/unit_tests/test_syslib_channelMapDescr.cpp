#include <array>

#include <gtest/gtest.h>

#include "syslib_channelMapDescr.h"

namespace {

TEST(ChannelMapDescrTest, InitUsesDefaultTableWhenDescriptorIsNull) {
  FDK_channelMapDescr descr = {nullptr, 77, 0};

  FDK_chMapDescr_init(nullptr, nullptr, 0, 1);

  EXPECT_EQ(descr.pMapInfoTab, nullptr);
  EXPECT_EQ(descr.mapInfoTabLen, 77u);
  EXPECT_EQ(descr.fPassThrough, 0u);
}

TEST(ChannelMapDescrTest, InitUsesDefaultTableWhenCustomTableIsMissing) {
  FDK_channelMapDescr descr = {};

  FDK_chMapDescr_init(&descr, nullptr, 0, 0);

  EXPECT_TRUE(FDK_chMapDescr_isValid(&descr));
  EXPECT_EQ(descr.fPassThrough, 0u);
  EXPECT_EQ(FDK_chMapDescr_getMapValue(&descr, 0, 3), 2u);
  EXPECT_EQ(FDK_chMapDescr_getMapValue(&descr, 3, 4), 3u);
  EXPECT_EQ(FDK_chMapDescr_getMapValue(&descr, 23, 0), 23u);
}

TEST(ChannelMapDescrTest, InitFallsBackToDefaultTableWhenCustomMapIsInvalid) {
  static const UCHAR invalidMap[] = {0, 0};
  static const CHANNEL_MAP_INFO invalidTable[] = {{invalidMap, 2}};
  FDK_channelMapDescr descr = {};

  FDK_chMapDescr_init(&descr, invalidTable, 1, 0);

  EXPECT_TRUE(FDK_chMapDescr_isValid(&descr));
  EXPECT_EQ(FDK_chMapDescr_getMapValue(&descr, 0, 0), 0u);
  EXPECT_EQ(FDK_chMapDescr_getMapValue(&descr, 1, 0), 1u);
}

TEST(ChannelMapDescrTest, InitKeepsValidCustomTableAndNormalizesPassThroughFlag) {
  static const UCHAR customMap0[] = {1, 0};
  static const UCHAR customMap1[] = {2, 0, 1};
  static const CHANNEL_MAP_INFO customTable[] = {{customMap0, 2}, {customMap1, 3}};
  FDK_channelMapDescr descr = {};

  FDK_chMapDescr_init(&descr, customTable, 2, 7);

  EXPECT_TRUE(FDK_chMapDescr_isValid(&descr));
  EXPECT_EQ(descr.fPassThrough, 1u);
  EXPECT_EQ(FDK_chMapDescr_getMapValue(&descr, 0, 0), 0u);
  EXPECT_EQ(FDK_chMapDescr_getMapValue(&descr, 2, 1), 2u);
}

TEST(ChannelMapDescrTest, GetMapValueUsesConfiguredMapWhenPassThroughIsDisabled) {
  static const UCHAR customMap[] = {2, 0, 1};
  static const CHANNEL_MAP_INFO customTable[] = {{customMap, 3}};
  FDK_channelMapDescr descr = {};

  FDK_chMapDescr_init(&descr, customTable, 1, 0);

  EXPECT_EQ(FDK_chMapDescr_getMapValue(&descr, 0, 0), 2u);
  EXPECT_EQ(FDK_chMapDescr_getMapValue(&descr, 1, 0), 0u);
  EXPECT_EQ(FDK_chMapDescr_getMapValue(&descr, 2, 0), 1u);
}

TEST(ChannelMapDescrTest, GetMapValuePassesThroughWhenIndexOrChannelIsOutOfRange) {
  static const UCHAR customMap[] = {1, 0};
  static const CHANNEL_MAP_INFO customTable[] = {{customMap, 2}};
  FDK_channelMapDescr descr = {};

  FDK_chMapDescr_init(&descr, customTable, 1, 0);

  EXPECT_EQ(FDK_chMapDescr_getMapValue(&descr, 2, 0), 2u);
  EXPECT_EQ(FDK_chMapDescr_getMapValue(&descr, 1, 1), 1u);
}

TEST(ChannelMapDescrTest, GetMapValuePassesThroughWhenMapTableIsMissing) {
  FDK_channelMapDescr descr = {nullptr, 1, 0};

  EXPECT_EQ(FDK_chMapDescr_getMapValue(&descr, 3, 0), 3u);
}

TEST(ChannelMapDescrTest, SetPassThroughRejectsMissingOrUninitializedDescriptor) {
  FDK_channelMapDescr descr = {};
  static const UCHAR customMap[] = {1, 0};
  static const CHANNEL_MAP_INFO zeroLengthTable[] = {{customMap, 2}};
  FDK_channelMapDescr zeroLengthDescr = {zeroLengthTable, 0, 0};

  EXPECT_EQ(FDK_chMapDescr_setPassThrough(nullptr, 1), 1);
  EXPECT_EQ(FDK_chMapDescr_setPassThrough(&descr, 1), 1);
  EXPECT_EQ(FDK_chMapDescr_setPassThrough(&zeroLengthDescr, 1), 1);
}

TEST(ChannelMapDescrTest, SetPassThroughTogglesMappedLookupBehavior) {
  static const UCHAR customMap[] = {1, 0};
  static const CHANNEL_MAP_INFO customTable[] = {{customMap, 2}};
  FDK_channelMapDescr descr = {};

  FDK_chMapDescr_init(&descr, customTable, 1, 0);
  ASSERT_EQ(FDK_chMapDescr_setPassThrough(&descr, 1), 0);
  EXPECT_EQ(FDK_chMapDescr_getMapValue(&descr, 0, 0), 0u);

  ASSERT_EQ(FDK_chMapDescr_setPassThrough(&descr, 0), 0);
  EXPECT_EQ(FDK_chMapDescr_getMapValue(&descr, 0, 0), 1u);
}

TEST(ChannelMapDescrTest, IsValidRejectsNullDescriptor) {
  EXPECT_FALSE(FDK_chMapDescr_isValid(nullptr));
}

TEST(ChannelMapDescrTest, IsValidRejectsOutOfRangeValueInSmallMap) {
  static const UCHAR invalidMap[] = {0, 2};
  static const CHANNEL_MAP_INFO invalidTable[] = {{invalidMap, 2}};
  FDK_channelMapDescr descr = {invalidTable, 1, 0};

  EXPECT_FALSE(FDK_chMapDescr_isValid(&descr));
}

TEST(ChannelMapDescrTest, IsValidRejectsDuplicateValueInLargeMap) {
  static const std::array<UCHAR, 33> invalidMap = {
      0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16,
      17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 31};
  static const CHANNEL_MAP_INFO invalidTable[] = {{invalidMap.data(), 33}};
  FDK_channelMapDescr descr = {invalidTable, 1, 0};

  EXPECT_FALSE(FDK_chMapDescr_isValid(&descr));
}

TEST(ChannelMapDescrTest, IsValidRejectsOutOfRangeValueInLargeMap) {
  static const std::array<UCHAR, 33> invalidMap = {
      0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16,
      17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 40};
  static const CHANNEL_MAP_INFO invalidTable[] = {{invalidMap.data(), 33}};
  FDK_channelMapDescr descr = {invalidTable, 1, 0};

  EXPECT_FALSE(FDK_chMapDescr_isValid(&descr));
}

TEST(ChannelMapDescrTest, IsValidAcceptsLargeUniqueMap) {
  static const std::array<UCHAR, 33> validMap = {
      0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16,
      17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32};
  static const CHANNEL_MAP_INFO validTable[] = {{validMap.data(), 33}};
  FDK_channelMapDescr descr = {validTable, 1, 0};

  EXPECT_TRUE(FDK_chMapDescr_isValid(&descr));
}

TEST(ChannelMapDescrTest, Wg4TableExposesExpectedHandledAndFallbackMappings) {
  FDK_channelMapDescr descr = {};

  FDK_chMapDescr_init(&descr, FDK_mapInfoTabWg4, FDK_mapInfoTabLenWg4, 0);

  EXPECT_TRUE(FDK_chMapDescr_isValid(&descr));
  EXPECT_EQ(FDK_chMapDescr_getMapValue(&descr, 0, 4), 3u);
  EXPECT_EQ(FDK_chMapDescr_getMapValue(&descr, 4, 5), 3u);
  EXPECT_EQ(FDK_chMapDescr_getMapValue(&descr, 7, 14), 7u);
}

TEST(ChannelMapDescrTest, InitUsesDefaultTableWhenCustomLengthIsZero) {
  static const UCHAR customMap[] = {1, 0};
  static const CHANNEL_MAP_INFO customTable[] = {{customMap, 2}};
  FDK_channelMapDescr descr = {};

  FDK_chMapDescr_init(&descr, customTable, 0, 0);

  EXPECT_TRUE(FDK_chMapDescr_isValid(&descr));
  EXPECT_EQ(FDK_chMapDescr_getMapValue(&descr, 0, 3), 2u);
}

}  // namespace
