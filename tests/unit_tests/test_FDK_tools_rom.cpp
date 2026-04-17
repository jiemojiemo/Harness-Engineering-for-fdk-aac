#include <gtest/gtest.h>

#include "FDK_tools_rom.h"

namespace {

TEST(FDKGetWindowSlopeTest, SelectsTablesAcrossSupportedRastersAndShapes) {
  const FIXP_WTP* radix2 = FDKgetWindowSlope(1024, 0);
  const FIXP_WTP* tenMs = FDKgetWindowSlope(960, 0);
  const FIXP_WTP* threeQuarter = FDKgetWindowSlope(768, 0);
  const FIXP_WTP* fallback = FDKgetWindowSlope(6, 0);
  const FIXP_WTP* kbd = FDKgetWindowSlope(1024, 1);

  ASSERT_NE(radix2, nullptr);
  ASSERT_NE(tenMs, nullptr);
  ASSERT_NE(threeQuarter, nullptr);
  ASSERT_NE(fallback, nullptr);
  ASSERT_NE(kbd, nullptr);

  EXPECT_EQ(radix2, SineWindow1024);
  EXPECT_EQ(tenMs, SineWindow960);
  EXPECT_EQ(threeQuarter, SineWindow768);
  EXPECT_EQ(fallback, SineWindow8);
  EXPECT_EQ(kbd, KBDWindow1024);
}

TEST(GetBitstreamElementListTest, ReusesGaLayoutForClassicProfiles) {
  const element_list_t* aacMono =
      getBitstreamElementList(AOT_AAC_LC, -1, 1, 0, 0);
  const element_list_t* sbrMono =
      getBitstreamElementList(AOT_SBR, -1, 1, 0, 0);
  const element_list_t* psStereo =
      getBitstreamElementList(AOT_PS, -1, 2, 0, 0);
  const element_list_t* gaCce =
      getBitstreamElementList(AOT_AAC_LC, -1, 2, 0, AC_EL_GA_CCE);

  ASSERT_NE(aacMono, nullptr);
  ASSERT_NE(sbrMono, nullptr);
  ASSERT_NE(psStereo, nullptr);
  ASSERT_NE(gaCce, nullptr);

  EXPECT_EQ(aacMono, sbrMono);
  EXPECT_NE(aacMono, psStereo);
  EXPECT_NE(gaCce, aacMono);
  EXPECT_NE(gaCce, psStereo);
}

TEST(GetBitstreamElementListTest, SplitsErAacByChannelCountAndEpConfig) {
  const element_list_t* monoEpc0 =
      getBitstreamElementList(AOT_ER_AAC_LC, 0, 1, 0, 0);
  const element_list_t* monoEpc1 =
      getBitstreamElementList(AOT_ER_AAC_LD, 1, 1, 0, 0);
  const element_list_t* stereoEpc0 =
      getBitstreamElementList(AOT_ER_AAC_LC, 0, 2, 0, 0);
  const element_list_t* stereoEpc1 =
      getBitstreamElementList(AOT_ER_AAC_LD, 1, 2, 0, 0);

  ASSERT_NE(monoEpc0, nullptr);
  ASSERT_NE(monoEpc1, nullptr);
  ASSERT_NE(stereoEpc0, nullptr);
  ASSERT_NE(stereoEpc1, nullptr);

  EXPECT_NE(monoEpc0, monoEpc1);
  EXPECT_NE(stereoEpc0, stereoEpc1);
  EXPECT_NE(monoEpc0, stereoEpc0);
}

TEST(GetBitstreamElementListTest, SelectsUsacLfeMonoAndStereoLayouts) {
  const element_list_t* usacLfe =
      getBitstreamElementList(AOT_USAC, 0, 1, 0, AC_EL_USAC_LFE);
  const element_list_t* usacMono =
      getBitstreamElementList(AOT_USAC, 0, 1, 0, 0);
  const element_list_t* usacStereo =
      getBitstreamElementList(AOT_USAC, 0, 2, 0, 0);

  ASSERT_NE(usacLfe, nullptr);
  ASSERT_NE(usacMono, nullptr);
  ASSERT_NE(usacStereo, nullptr);

  EXPECT_NE(usacLfe, usacMono);
  EXPECT_NE(usacLfe, usacStereo);
  EXPECT_NE(usacMono, usacStereo);
}

TEST(GetBitstreamElementListTest, SelectsScalableAndEldLayoutsFromEpConfig) {
  const element_list_t* scalMonoEpc0 =
      getBitstreamElementList(AOT_ER_AAC_SCAL, 0, 1, 0, 0);
  const element_list_t* scalMonoEpc1 =
      getBitstreamElementList(AOT_ER_AAC_SCAL, 1, 1, 0, 0);
  const element_list_t* scalStereoEpc0 =
      getBitstreamElementList(AOT_ER_AAC_SCAL, 0, 2, 0, 0);
  const element_list_t* scalStereoEpc1 =
      getBitstreamElementList(AOT_ER_AAC_SCAL, 1, 2, 0, 0);
  const element_list_t* eldMonoEpc0 =
      getBitstreamElementList(AOT_ER_AAC_ELD, 0, 1, 0, 0);
  const element_list_t* eldMonoEpc1 =
      getBitstreamElementList(AOT_ER_AAC_ELD, 1, 1, 0, 0);
  const element_list_t* eldStereoEpc0 =
      getBitstreamElementList(AOT_ER_AAC_ELD, 0, 2, 0, 0);
  const element_list_t* eldStereoEpc1 =
      getBitstreamElementList(AOT_ER_AAC_ELD, 1, 2, 0, 0);

  EXPECT_NE(scalMonoEpc0, scalMonoEpc1);
  EXPECT_NE(scalStereoEpc0, scalStereoEpc1);
  EXPECT_EQ(eldMonoEpc0, eldMonoEpc1);
  EXPECT_NE(eldStereoEpc0, eldStereoEpc1);
}

TEST(GetBitstreamElementListTest, SelectsDrmLayoutsAndRejectsUnknownAots) {
  const element_list_t* drmMono =
      getBitstreamElementList(AOT_DRM_AAC, 1, 1, 0, 0);
  const element_list_t* drmStereo =
      getBitstreamElementList(AOT_DRM_SBR, 1, 2, 0, 0);
  const element_list_t* drmPsStereo =
      getBitstreamElementList(AOT_DRM_MPEG_PS, 1, 2, 0, 0);
  const element_list_t* drmSurroundMono =
      getBitstreamElementList(AOT_DRM_SURROUND, 1, 1, 0, 0);

  ASSERT_NE(drmMono, nullptr);
  ASSERT_NE(drmStereo, nullptr);
  ASSERT_NE(drmPsStereo, nullptr);
  ASSERT_NE(drmSurroundMono, nullptr);

  EXPECT_NE(drmMono, drmStereo);
  EXPECT_EQ(drmStereo, drmPsStereo);
  EXPECT_EQ(drmMono, drmSurroundMono);
  EXPECT_EQ(getBitstreamElementList(AOT_NULL_OBJECT, 0, 2, 0, 0), nullptr);
}

}  // namespace
