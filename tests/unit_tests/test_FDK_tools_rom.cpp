#include <gtest/gtest.h>

#include "FDK_tools_rom.h"

namespace {

TEST(FDKGetWindowSlopeTest, SelectsRadix2SineWindow) {
  EXPECT_EQ(FDKgetWindowSlope(1024, 0), SineWindow1024);
}

TEST(FDKGetWindowSlopeTest, SelectsTenMillisecondSineWindow) {
  EXPECT_EQ(FDKgetWindowSlope(960, 0), SineWindow960);
}

TEST(FDKGetWindowSlopeTest, SelectsThreeQuarterSineWindow) {
  EXPECT_EQ(FDKgetWindowSlope(768, 0), SineWindow768);
}

TEST(FDKGetWindowSlopeTest, FallsBackToRadix2WindowForUnknownRaster) {
  EXPECT_EQ(FDKgetWindowSlope(6, 0), SineWindow8);
}

TEST(FDKGetWindowSlopeTest, SelectsKbdWindowForShapeOne) {
  EXPECT_EQ(FDKgetWindowSlope(1024, 1), KBDWindow1024);
}

TEST(GetBitstreamElementListTest, ReusesMonoGaLayoutForSbrAlias) {
  const element_list_t* aacMono =
      getBitstreamElementList(AOT_AAC_LC, -1, 1, 0, 0);
  const element_list_t* sbrMono =
      getBitstreamElementList(AOT_SBR, -1, 1, 0, 0);

  ASSERT_NE(aacMono, nullptr);
  ASSERT_NE(sbrMono, nullptr);

  EXPECT_EQ(aacMono, sbrMono);
}

TEST(GetBitstreamElementListTest, SelectsStereoGaLayoutForPsProfile) {
  const element_list_t* aacStereo =
      getBitstreamElementList(AOT_AAC_LC, -1, 2, 0, 0);
  const element_list_t* psStereo =
      getBitstreamElementList(AOT_PS, -1, 2, 0, 0);

  ASSERT_NE(aacStereo, nullptr);
  ASSERT_NE(psStereo, nullptr);

  EXPECT_EQ(aacStereo, psStereo);
}

TEST(GetBitstreamElementListTest, SelectsDedicatedGaCceLayoutWhenFlagIsSet) {
  const element_list_t* stereo =
      getBitstreamElementList(AOT_AAC_LC, -1, 2, 0, 0);
  const element_list_t* gaCce =
      getBitstreamElementList(AOT_AAC_LC, -1, 2, 0, AC_EL_GA_CCE);

  ASSERT_NE(stereo, nullptr);
  ASSERT_NE(gaCce, nullptr);

  EXPECT_NE(gaCce, stereo);
}

TEST(GetBitstreamElementListTest, SelectsDifferentMonoErAacLayoutsPerEpConfig) {
  const element_list_t* monoEpc0 =
      getBitstreamElementList(AOT_ER_AAC_LC, 0, 1, 0, 0);
  const element_list_t* monoEpc1 =
      getBitstreamElementList(AOT_ER_AAC_LD, 1, 1, 0, 0);

  ASSERT_NE(monoEpc0, nullptr);
  ASSERT_NE(monoEpc1, nullptr);

  EXPECT_NE(monoEpc0, monoEpc1);
}

TEST(GetBitstreamElementListTest, SelectsDifferentStereoErAacLayoutsPerEpConfig) {
  const element_list_t* stereoEpc0 =
      getBitstreamElementList(AOT_ER_AAC_LC, 0, 2, 0, 0);
  const element_list_t* stereoEpc1 =
      getBitstreamElementList(AOT_ER_AAC_LD, 1, 2, 0, 0);

  ASSERT_NE(stereoEpc0, nullptr);
  ASSERT_NE(stereoEpc1, nullptr);

  EXPECT_NE(stereoEpc0, stereoEpc1);
}

TEST(GetBitstreamElementListTest, SelectsDedicatedUsacLfeLayout) {
  const element_list_t* usacLfe =
      getBitstreamElementList(AOT_USAC, 0, 1, 0, AC_EL_USAC_LFE);
  const element_list_t* usacMono =
      getBitstreamElementList(AOT_USAC, 0, 1, 0, 0);

  ASSERT_NE(usacLfe, nullptr);
  ASSERT_NE(usacMono, nullptr);

  EXPECT_NE(usacLfe, usacMono);
}

TEST(GetBitstreamElementListTest, SplitsUsacMonoAndStereoLayouts) {
  const element_list_t* usacMono =
      getBitstreamElementList(AOT_USAC, 0, 1, 0, 0);
  const element_list_t* usacStereo =
      getBitstreamElementList(AOT_USAC, 0, 2, 0, 0);

  ASSERT_NE(usacMono, nullptr);
  ASSERT_NE(usacStereo, nullptr);

  EXPECT_NE(usacMono, usacStereo);
}

TEST(GetBitstreamElementListTest, SelectsScalableMonoLayoutsFromEpConfig) {
  const element_list_t* scalMonoEpc0 =
      getBitstreamElementList(AOT_ER_AAC_SCAL, 0, 1, 0, 0);
  const element_list_t* scalMonoEpc1 =
      getBitstreamElementList(AOT_ER_AAC_SCAL, 1, 1, 0, 0);

  EXPECT_NE(scalMonoEpc0, scalMonoEpc1);
}

TEST(GetBitstreamElementListTest, SelectsScalableStereoLayoutsFromEpConfig) {
  const element_list_t* scalStereoEpc0 =
      getBitstreamElementList(AOT_ER_AAC_SCAL, 0, 2, 0, 0);
  const element_list_t* scalStereoEpc1 =
      getBitstreamElementList(AOT_ER_AAC_SCAL, 1, 2, 0, 0);

  EXPECT_NE(scalStereoEpc0, scalStereoEpc1);
}

TEST(GetBitstreamElementListTest, ReusesEldMonoLayoutAcrossEpConfigs) {
  const element_list_t* eldMonoEpc0 =
      getBitstreamElementList(AOT_ER_AAC_ELD, 0, 1, 0, 0);
  const element_list_t* eldMonoEpc1 =
      getBitstreamElementList(AOT_ER_AAC_ELD, 1, 1, 0, 0);

  EXPECT_EQ(eldMonoEpc0, eldMonoEpc1);
}

TEST(GetBitstreamElementListTest, SelectsDifferentEldStereoLayoutsFromEpConfig) {
  const element_list_t* eldStereoEpc0 =
      getBitstreamElementList(AOT_ER_AAC_ELD, 0, 2, 0, 0);
  const element_list_t* eldStereoEpc1 =
      getBitstreamElementList(AOT_ER_AAC_ELD, 1, 2, 0, 0);

  EXPECT_NE(eldStereoEpc0, eldStereoEpc1);
}

TEST(GetBitstreamElementListTest, SelectsDrmMonoLayout) {
  const element_list_t* drmMono =
      getBitstreamElementList(AOT_DRM_AAC, 1, 1, 0, 0);

  ASSERT_NE(drmMono, nullptr);
  EXPECT_EQ(drmMono,
            getBitstreamElementList(AOT_DRM_SURROUND, 1, 1, 0, 0));
}

TEST(GetBitstreamElementListTest, ReusesDrmStereoLayoutAcrossDrmProfiles) {
  const element_list_t* drmStereo =
      getBitstreamElementList(AOT_DRM_SBR, 1, 2, 0, 0);
  const element_list_t* drmPsStereo =
      getBitstreamElementList(AOT_DRM_MPEG_PS, 1, 2, 0, 0);

  ASSERT_NE(drmStereo, nullptr);
  ASSERT_NE(drmPsStereo, nullptr);

  EXPECT_EQ(drmStereo, drmPsStereo);
}

TEST(GetBitstreamElementListTest, RejectsUnknownAots) {
  EXPECT_EQ(getBitstreamElementList(AOT_NULL_OBJECT, 0, 2, 0, 0), nullptr);
}

}  // namespace
