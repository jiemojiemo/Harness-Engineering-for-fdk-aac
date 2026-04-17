#include <array>

#include <gtest/gtest.h>

#define QmfTransposerCreate QmfTransposerCreate_for_test
#define QmfTransposerReInit QmfTransposerReInit_for_test
#define QmfTransposerClose QmfTransposerClose_for_test
#define QmfTransposerApply QmfTransposerApply_for_test
#define GetxOverBandQmfTransposer GetxOverBandQmfTransposer_for_test
#define Get41SbrQmfTransposer Get41SbrQmfTransposer_for_test
#define scaleUp scaleUp_for_test
#include "../../libSBRdec/src/hbe.cpp"
#undef QmfTransposerCreate
#undef QmfTransposerReInit
#undef QmfTransposerClose
#undef QmfTransposerApply
#undef GetxOverBandQmfTransposer
#undef Get41SbrQmfTransposer
#undef scaleUp

namespace {

struct BandTables {
  std::array<UCHAR, 5> low = {};
  std::array<UCHAR, 16> high = {};
  UCHAR *tables[2] = {low.data(), high.data()};
  UCHAR counts[2] = {4, 0};

  BandTables(UCHAR start, UCHAR stop)
      : low{start, static_cast<UCHAR>(start + 2),
            static_cast<UCHAR>(start + 6), static_cast<UCHAR>(start + 12),
            stop} {
    UCHAR value = start;
    UCHAR index = 0;
    while (value < stop && index + 1 < high.size()) {
      high[index++] = value;
      value = static_cast<UCHAR>(value + 2);
    }
    high[index++] = stop;
    counts[1] = static_cast<UCHAR>(index - 1);
  }
};

HANDLE_HBE_TRANSPOSER CreateTransposer(int frameSize, int disableCrossProducts,
                                       int sbr41) {
  HANDLE_HBE_TRANSPOSER transposer = nullptr;
  EXPECT_EQ(QmfTransposerCreate_for_test(&transposer, frameSize,
                                         disableCrossProducts, sbr41),
            SBRDEC_OK);
  return transposer;
}

}  // namespace

TEST(QmfTransposerCreateTest, InitializesDualRateStateAndAccessors) {
  HANDLE_HBE_TRANSPOSER transposer = CreateTransposer(1024, 0, 0);
  ASSERT_NE(transposer, nullptr);

  EXPECT_EQ(transposer->noCols, 32);
  EXPECT_EQ(transposer->noChannels, 32);
  EXPECT_EQ(transposer->qmfInBufSize, QMF_WIN_LEN);
  EXPECT_EQ(transposer->qmfOutBufSize, 2 * (16 + QMF_WIN_LEN - 1));
  EXPECT_EQ(transposer->bXProducts[0], 1);
  EXPECT_EQ(Get41SbrQmfTransposer_for_test(transposer), 0);
  EXPECT_EQ(GetxOverBandQmfTransposer_for_test(transposer),
            transposer->xOverQmf);

  QmfTransposerClose_for_test(transposer);
}

TEST(QmfTransposerCreateTest, DisablesCrossProductsForFourToOneState) {
  HANDLE_HBE_TRANSPOSER transposer = CreateTransposer(768, 1, 1);
  ASSERT_NE(transposer, nullptr);

  EXPECT_EQ(transposer->noCols, 32);
  EXPECT_EQ(transposer->noChannels, 24);
  EXPECT_EQ(transposer->bSbr41, 1);
  EXPECT_EQ(transposer->bXProducts[0], 0);
  EXPECT_EQ(transposer->bXProducts[1], 0);
  EXPECT_EQ(transposer->bXProducts[2], 0);
  EXPECT_EQ(Get41SbrQmfTransposer_for_test(transposer), 1);

  QmfTransposerClose_for_test(transposer);
}

TEST(QmfTransposerAccessorsTest, AcceptNullHandles) {
  EXPECT_EQ(GetxOverBandQmfTransposer_for_test(nullptr), nullptr);
  EXPECT_EQ(Get41SbrQmfTransposer_for_test(nullptr), 0);
  EXPECT_EQ(QmfTransposerReInit_for_test(nullptr, nullptr, nullptr), SBRDEC_OK);

  QmfTransposerClose_for_test(nullptr);
}

TEST(QmfTransposerReInitTest, BuildsCrossoverTableFromFrequencyBands) {
  HANDLE_HBE_TRANSPOSER transposer = CreateTransposer(1024, 0, 0);
  ASSERT_NE(transposer, nullptr);
  BandTables bands(12, 48);

  ASSERT_EQ(QmfTransposerReInit_for_test(transposer, bands.tables,
                                         bands.counts),
            SBRDEC_OK);

  EXPECT_EQ(transposer->startBand, 12);
  EXPECT_EQ(transposer->stopBand, 48);
  EXPECT_EQ(transposer->synthSize, 12);
  EXPECT_EQ(transposer->kstart, startSubband2kL[12]);
  EXPECT_EQ(transposer->xOverQmf[0], 12);
  EXPECT_EQ(transposer->xOverQmf[1], 24);
  EXPECT_EQ(transposer->xOverQmf[2], 36);
  EXPECT_EQ(transposer->xOverQmf[3], 48);
  EXPECT_EQ(transposer->maxStretch, 4);

  QmfTransposerClose_for_test(transposer);
}

TEST(QmfTransposerReInitTest, SupportsConfiguredSynthesisSizes) {
  const std::array<UCHAR, 4> starts = {4, 12, 20, 28};
  const std::array<int, 4> synthSizes = {8, 12, 16, 20};

  for (size_t i = 0; i < starts.size(); ++i) {
    SCOPED_TRACE(::testing::Message()
                 << "start=" << static_cast<int>(starts[i]));
    HANDLE_HBE_TRANSPOSER transposer = CreateTransposer(1024, 0, 0);
    ASSERT_NE(transposer, nullptr);
    BandTables bands(starts[i], static_cast<UCHAR>(starts[i] + 28));

    EXPECT_EQ(QmfTransposerReInit_for_test(transposer, bands.tables,
                                           bands.counts),
              SBRDEC_OK);
    EXPECT_EQ(transposer->synthSize, synthSizes[i]);

    QmfTransposerClose_for_test(transposer);
  }
}

TEST(QmfTransposerReInitTest, RejectsUnsupportedSmallSynthesisSize) {
  HANDLE_HBE_TRANSPOSER transposer = CreateTransposer(1024, 0, 0);
  ASSERT_NE(transposer, nullptr);
  BandTables bands(0, 28);

  EXPECT_EQ(QmfTransposerReInit_for_test(transposer, bands.tables,
                                         bands.counts),
            SBRDEC_UNSUPPORTED_CONFIG);
  EXPECT_EQ(transposer->synthSize, 4);

  QmfTransposerClose_for_test(transposer);
}

TEST(HbeScaleFactorFrameTest, SelectsCrossProductAndFallbackScales) {
  EXPECT_EQ(getHBEScaleFactorFrame(0, 2, pmin - 1), 24);
  EXPECT_EQ(getHBEScaleFactorFrame(0, 3, pmin - 1), 25);
  EXPECT_EQ(getHBEScaleFactorFrame(0, 2, pmin), 26);
  EXPECT_EQ(getHBEScaleFactorFrame(1, 4, 2 * pmin - 1), 25);
  EXPECT_EQ(getHBEScaleFactorFrame(1, 4, 2 * pmin), 26);
}

TEST(HbeCalculateCenterTest, ClearsCenterForZeroEnergy) {
  FIXP_DBL centerReal = FL2FXCONST_DBL(0.25f);
  FIXP_DBL centerImag = FL2FXCONST_DBL(0.25f);
  INT exponent = 3;

  calculateCenterFIXP(FL2FXCONST_DBL(0.0f), FL2FXCONST_DBL(0.0f),
                      &centerReal, &centerImag, &exponent, 2, 0);

  EXPECT_EQ(centerReal, FL2FXCONST_DBL(0.0f));
  EXPECT_EQ(centerImag, FL2FXCONST_DBL(0.0f));
  EXPECT_EQ(exponent, 0);
}

TEST(HbeCalculateCenterTest, ProducesCentersForSupportedStretchOrders) {
  for (int stretch = 2; stretch <= 4; ++stretch) {
    FIXP_DBL centerReal = 0;
    FIXP_DBL centerImag = 0;
    INT exponent = 1;

    calculateCenterFIXP(FL2FXCONST_DBL(0.25f), FL2FXCONST_DBL(0.125f),
                        &centerReal, &centerImag, &exponent, stretch,
                        stretch - 2);

    EXPECT_NE(centerReal | centerImag, 0);
    EXPECT_GE(exponent, 0);
  }
}

TEST(HbeAddHighBandPartTest, LeavesOutputUnchangedForZeroGain) {
  FIXP_DBL outReal = FL2FXCONST_DBL(0.125f);
  FIXP_DBL outImag = FL2FXCONST_DBL(-0.125f);

  addHighBandPart(FL2FXCONST_DBL(0.0f), FL2FXCONST_DBL(0.0f), 0,
                  FL2FXCONST_DBL(0.5f), FL2FXCONST_DBL(0.25f),
                  FL2FXCONST_DBL(0.25f), 0, 2, 26, &outReal, &outImag);

  EXPECT_EQ(outReal, FL2FXCONST_DBL(0.125f));
  EXPECT_EQ(outImag, FL2FXCONST_DBL(-0.125f));
}
