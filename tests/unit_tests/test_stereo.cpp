#include <algorithm>
#include <array>
#include <initializer_list>
#include <utility>

#include <gtest/gtest.h>

#include "aac_rom.h"
#include "channelinfo.h"
#include "stereo.h"

namespace {

FDK_BITSTREAM MakeReader(
    std::array<UCHAR, 16> *buffer,
    std::initializer_list<std::pair<UINT, UINT>> bitFields) {
  FDK_BITSTREAM writer;
  FDKinitBitStream(&writer, buffer->data(), buffer->size(), 0, BS_WRITER);
  for (const auto &field : bitFields) {
    FDKwriteBits(&writer, field.first, field.second);
  }

  FDK_BITSTREAM reader;
  FDKinitBitStream(&reader, buffer->data(), buffer->size(),
                   FDKgetValidBits(&writer), BS_READER);
  return reader;
}

struct StereoApplyHarness {
  CAacDecoderChannelInfo left = {};
  CAacDecoderChannelInfo right = {};
  CAacDecoderDynamicData leftDynamic = {};
  CAacDecoderDynamicData rightDynamic = {};
  CAacDecoderCommonData commonData = {};
  CAacDecoderCommonStaticData commonStaticData = {};
  CCplxPredictionData complexPredictionData = {};
  std::array<FIXP_DBL, 8> leftSpectrum = {};
  std::array<FIXP_DBL, 8> rightSpectrum = {};
  std::array<SHORT, 3> bandOffsets = {0, 4, 8};
  std::array<UCHAR, 1> windowGroupLength = {1};
  CAacDecoderChannelInfo *channels[2] = {&left, &right};

  StereoApplyHarness() {
    left.pDynData = &leftDynamic;
    right.pDynData = &rightDynamic;
    left.pComData = &commonData;
    right.pComData = &commonData;
    commonStaticData.cplxPredictionData = &complexPredictionData;
    left.pComStaticData = &commonStaticData;
    right.pComStaticData = &commonStaticData;
    left.pSpectralCoefficient = leftSpectrum.data();
    right.pSpectralCoefficient = rightSpectrum.data();
    left.granuleLength = 4;
    right.granuleLength = 4;
    left.icsInfo.WindowSequence = BLOCK_LONG;
    right.icsInfo.WindowSequence = BLOCK_LONG;
    left.icsInfo.WindowShape = SHAPE_SINE;
    right.icsInfo.WindowShape = SHAPE_SINE;
  }

  void ApplyMs(int maxSfbOutside, int transmittedLeft, int transmittedRight) {
    CJointStereo_ApplyMS(
        channels, nullptr, leftSpectrum.data(), rightSpectrum.data(),
        leftDynamic.aSfbScale, rightDynamic.aSfbScale, left.specScale,
        right.specScale, bandOffsets.data(), windowGroupLength.data(), 1,
        maxSfbOutside, transmittedLeft, transmittedRight,
        commonData.jointStereoData.store_dmx_re_prev,
        &commonData.jointStereoData.store_dmx_re_prev_e, 1);
  }

  void ApplyIs(int transmittedBands) {
    CJointStereo_ApplyIS(channels, bandOffsets.data(), windowGroupLength.data(),
                         1, transmittedBands);
  }
};

}  // namespace

TEST(CJointStereoReadTest, ReadsSparseMidSideMaskPerWindowGroup) {
  std::array<UCHAR, 16> buffer = {};
  FDK_BITSTREAM bitstream =
      MakeReader(&buffer, {{1, 2}, {1, 1}, {0, 1}, {1, 1}, {0, 1}, {1, 1},
                           {1, 1}});
  CJointStereoData jointStereoData = {};

  const int result = CJointStereo_Read(&bitstream, &jointStereoData, 2, 3, 3,
                                       nullptr, nullptr, 0, 3, BLOCK_LONG, 0);

  EXPECT_EQ(result, 0);
  EXPECT_EQ(jointStereoData.MsMaskPresent, 1);
  EXPECT_EQ(jointStereoData.MsUsed[0], 1);
  EXPECT_EQ(jointStereoData.MsUsed[1], 2);
  EXPECT_EQ(jointStereoData.MsUsed[2], 3);
}

TEST(CJointStereoReadTest, FillsFullSpectrumMaskAndClearsPredictionState) {
  std::array<UCHAR, 16> buffer = {};
  FDK_BITSTREAM bitstream = MakeReader(&buffer, {{2, 2}});
  CJointStereoData jointStereoData = {};
  CJointStereoPersistentData persistentData = {};
  CCplxPredictionData predictionData = {};
  std::fill(std::begin(jointStereoData.MsUsed), std::end(jointStereoData.MsUsed),
            0xaa);
  persistentData.alpha_q_re_prev[0][0] = 7;
  persistentData.alpha_q_im_prev[0][1] = 9;
  predictionData.pred_dir = 1;
  predictionData.complex_coef = 1;
  predictionData.use_prev_frame = 1;

  const int result =
      CJointStereo_Read(&bitstream, &jointStereoData, 1, 3, 3, &persistentData,
                        &predictionData, 1, 3, BLOCK_LONG, 0);

  EXPECT_EQ(result, 0);
  EXPECT_EQ(jointStereoData.MsMaskPresent, 2);
  EXPECT_TRUE(std::all_of(jointStereoData.MsUsed, jointStereoData.MsUsed + 3,
                          [](UCHAR mask) { return mask == 255; }));
  EXPECT_EQ(jointStereoData.MsUsed[3], 0xaa);
  EXPECT_EQ(jointStereoData.cplx_pred_flag, 0);
  EXPECT_EQ(predictionData.pred_dir, 0);
  EXPECT_EQ(predictionData.complex_coef, 0);
  EXPECT_EQ(predictionData.use_prev_frame, 0);
  EXPECT_EQ(persistentData.alpha_q_re_prev[0][0], 0);
  EXPECT_EQ(persistentData.alpha_q_im_prev[0][1], 0);
  EXPECT_EQ(persistentData.winGroupsPrev, 1);
}

TEST(CJointStereoReadTest, RejectsComplexPredictionMaskWhenInactiveForUsac) {
  std::array<UCHAR, 16> buffer = {};
  FDK_BITSTREAM bitstream = MakeReader(&buffer, {{3, 2}});
  CJointStereoData jointStereoData = {};

  const int result =
      CJointStereo_Read(&bitstream, &jointStereoData, 1, 2, 2, nullptr,
                        nullptr, 0, 2, BLOCK_LONG, AC_USAC);

  EXPECT_EQ(result, -1);
  EXPECT_EQ(jointStereoData.MsMaskPresent, 3);
}

TEST(CJointStereoApplyMSTest, AppliesMidSideForSharedBand) {
  StereoApplyHarness h;
  h.leftSpectrum = {16, 12, 8, 4, 0, 0, 0, 0};
  h.rightSpectrum = {4, 2, -4, -2, 0, 0, 0, 0};
  h.commonData.jointStereoData.MsUsed[0] = 1;

  h.ApplyMs(1, 1, 1);

  EXPECT_EQ(h.leftDynamic.aSfbScale[0], 1);
  EXPECT_EQ(h.rightDynamic.aSfbScale[0], 1);
  EXPECT_EQ(h.leftSpectrum[0], 10);
  EXPECT_EQ(h.leftSpectrum[1], 7);
  EXPECT_EQ(h.leftSpectrum[2], 2);
  EXPECT_EQ(h.leftSpectrum[3], 1);
  EXPECT_EQ(h.rightSpectrum[0], 6);
  EXPECT_EQ(h.rightSpectrum[1], 5);
  EXPECT_EQ(h.rightSpectrum[2], 6);
  EXPECT_EQ(h.rightSpectrum[3], 3);
}

TEST(CJointStereoApplyMSTest, CopiesLeftOnlyBandIntoRightChannel) {
  StereoApplyHarness h;
  h.leftSpectrum = {1, 2, 3, 4, 9, 8, 7, 6};
  h.rightSpectrum = {5, 6, 7, 8, 0, 0, 0, 0};
  h.leftDynamic.aSfbScale[1] = 4;
  h.rightDynamic.aSfbScale[1] = 1;
  h.commonData.jointStereoData.MsUsed[1] = 1;

  h.ApplyMs(1, 2, 1);

  EXPECT_EQ(h.rightDynamic.aSfbScale[1], 4);
  EXPECT_EQ((std::array<FIXP_DBL, 4>{h.rightSpectrum[4], h.rightSpectrum[5],
                                     h.rightSpectrum[6], h.rightSpectrum[7]}),
            (std::array<FIXP_DBL, 4>{9, 8, 7, 6}));
}

TEST(CJointStereoApplyISTest, AppliesOutOfPhaseIntensityScale) {
  StereoApplyHarness h;
  h.leftSpectrum = {FL2FXCONST_DBL(0.25f), FL2FXCONST_DBL(-0.125f), 0, 0,
                    0, 0, 0, 0};
  h.leftDynamic.aSfbScale[0] = 2;
  h.rightDynamic.aCodeBook[0] = INTENSITY_HCB2;
  h.rightDynamic.aScaleFactor[0] = -100;

  h.ApplyIs(1);

  const FIXP_DBL expectedScale = -MantissaTable[0][0];
  EXPECT_EQ(h.rightDynamic.aSfbScale[0], 3);
  EXPECT_EQ(h.rightSpectrum[0], fMult(h.leftSpectrum[0], expectedScale));
  EXPECT_EQ(h.rightSpectrum[1], fMult(h.leftSpectrum[1], expectedScale));
}
