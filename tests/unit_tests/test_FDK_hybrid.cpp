#include <array>

#include <gtest/gtest.h>

#define FDKhybridAnalysisApply FDKhybridAnalysisApply_for_test
#define FDKhybridAnalysisClose FDKhybridAnalysisClose_for_test
#define FDKhybridAnalysisInit FDKhybridAnalysisInit_for_test
#define FDKhybridAnalysisOpen FDKhybridAnalysisOpen_for_test
#define FDKhybridAnalysisScaleStates FDKhybridAnalysisScaleStates_for_test
#define FDKhybridSynthesisApply FDKhybridSynthesisApply_for_test
#define FDKhybridSynthesisInit FDKhybridSynthesisInit_for_test
#include "../../libFDK/src/FDK_hybrid.cpp"
#undef FDKhybridAnalysisApply
#undef FDKhybridAnalysisClose
#undef FDKhybridAnalysisInit
#undef FDKhybridAnalysisOpen
#undef FDKhybridAnalysisScaleStates
#undef FDKhybridSynthesisApply
#undef FDKhybridSynthesisInit

namespace {

constexpr size_t kMemorySize = 1024;

struct HybridAnalysisHarness {
  FDK_ANA_HYB_FILTER filter = {};
  std::array<FIXP_DBL, kMemorySize> lfMemory = {};
  std::array<FIXP_DBL, kMemorySize> hfMemory = {};

  void Open() {
    EXPECT_EQ(FDKhybridAnalysisOpen_for_test(
                  &filter, lfMemory.data(), static_cast<UINT>(sizeof(lfMemory)),
                  hfMemory.data(), static_cast<UINT>(sizeof(hfMemory))),
              0);
  }
};

struct HybridSynthesisHarness {
  FDK_SYN_HYB_FILTER filter = {};
};

void FillRamp(std::array<FIXP_DBL, 13>& values, FIXP_DBL base) {
  for (size_t i = 0; i < values.size(); ++i) {
    values[i] = base + static_cast<FIXP_DBL>(i);
  }
}

}  // namespace

TEST(FDKhybridAnalysisOpenTest, StoresExternalBuffers) {
  HybridAnalysisHarness harness;

  harness.Open();

  EXPECT_EQ(harness.filter.pLFmemory, harness.lfMemory.data());
  EXPECT_EQ(harness.filter.pHFmemory, harness.hfMemory.data());
  EXPECT_EQ(harness.filter.LFmemorySize, sizeof(harness.lfMemory));
  EXPECT_EQ(harness.filter.HFmemorySize, sizeof(harness.hfMemory));
}

TEST(FDKhybridAnalysisCloseTest, ClearsStoredPointers) {
  HybridAnalysisHarness harness;

  harness.Open();
  EXPECT_EQ(FDKhybridAnalysisClose_for_test(&harness.filter), 0);

  EXPECT_EQ(harness.filter.pLFmemory, nullptr);
  EXPECT_EQ(harness.filter.pHFmemory, nullptr);
  EXPECT_EQ(harness.filter.LFmemorySize, 0u);
  EXPECT_EQ(harness.filter.HFmemorySize, 0u);
  EXPECT_EQ(FDKhybridAnalysisClose_for_test(nullptr), 0);
}

TEST(FDKhybridAnalysisInitTest, RejectsInvalidMode) {
  HybridAnalysisHarness harness;

  harness.Open();

  EXPECT_EQ(FDKhybridAnalysisInit_for_test(
                &harness.filter, static_cast<FDK_HYBRID_MODE>(99), 71, 71, 1),
            -1);
}

TEST(FDKhybridAnalysisInitTest, RejectsTooSmallMemories) {
  FDK_ANA_HYB_FILTER filter = {};
  std::array<FIXP_DBL, 1> lfMemory = {};
  std::array<FIXP_DBL, 1024> hfMemory = {};

  EXPECT_EQ(FDKhybridAnalysisOpen_for_test(
                &filter, lfMemory.data(), static_cast<UINT>(sizeof(lfMemory)),
                hfMemory.data(), static_cast<UINT>(sizeof(hfMemory))),
            0);
  EXPECT_EQ(FDKhybridAnalysisInit_for_test(&filter, THREE_TO_TEN, 71, 71, 1),
            -2);

  std::array<FIXP_DBL, 1024> lfMemoryBig = {};
  std::array<FIXP_DBL, 1> hfMemorySmall = {};
  EXPECT_EQ(FDKhybridAnalysisOpen_for_test(
                &filter, lfMemoryBig.data(), static_cast<UINT>(sizeof(lfMemoryBig)),
                hfMemorySmall.data(), static_cast<UINT>(sizeof(hfMemorySmall))),
            0);
  EXPECT_EQ(FDKhybridAnalysisInit_for_test(&filter, THREE_TO_TEN, 71, 71, 1),
            -3);
}

TEST(FDKhybridAnalysisInitTest, AcceptsThreeToTwelveMode) {
  HybridAnalysisHarness harness;

  harness.Open();

  EXPECT_EQ(FDKhybridAnalysisInit_for_test(&harness.filter, THREE_TO_TWELVE, 71,
                                           71, 1),
            0);
  EXPECT_EQ(harness.filter.pSetup->nrQmfBands, 3);
}

TEST(FDKhybridAnalysisInitTest, AcceptsThreeToSixteenMode) {
  HybridAnalysisHarness harness;

  harness.Open();

  EXPECT_EQ(FDKhybridAnalysisInit_for_test(&harness.filter, THREE_TO_SIXTEEN, 71,
                                           71, 1),
            0);
  EXPECT_EQ(harness.filter.pSetup->nrQmfBands, 3);
}

TEST(FDKhybridAnalysisInitTest, ClearsStatesWhenRequested) {
  HybridAnalysisHarness harness;

  harness.lfMemory.fill(static_cast<FIXP_DBL>(17));
  harness.hfMemory.fill(static_cast<FIXP_DBL>(23));
  harness.Open();

  ASSERT_EQ(FDKhybridAnalysisInit_for_test(&harness.filter, THREE_TO_TEN, 71,
                                           71, 1),
            0);

  EXPECT_EQ(harness.filter.bufferLFpos, 12);
  EXPECT_EQ(harness.filter.bufferHFpos, 0);
  EXPECT_EQ(harness.lfMemory[0], 0);
  EXPECT_EQ(harness.lfMemory[12], 0);
  EXPECT_EQ(harness.hfMemory[0], 0);
  EXPECT_EQ(harness.hfMemory[17], 0);
}

TEST(FDKhybridAnalysisInitTest, LeavesHFStateUntouchedWithoutExtraBands) {
  HybridAnalysisHarness harness;

  harness.lfMemory.fill(static_cast<FIXP_DBL>(17));
  harness.hfMemory.fill(static_cast<FIXP_DBL>(23));
  harness.Open();

  ASSERT_EQ(FDKhybridAnalysisInit_for_test(&harness.filter, THREE_TO_TEN, 3, 3,
                                           1),
            0);

  EXPECT_EQ(harness.filter.bufferLFpos, 12);
  EXPECT_EQ(harness.filter.bufferHFpos, 0);
  EXPECT_EQ(harness.hfMemory[0], static_cast<FIXP_DBL>(23));
  EXPECT_EQ(harness.hfMemory[17], static_cast<FIXP_DBL>(23));
}

TEST(FDKhybridAnalysisInitTest, AllowsZeroSizedHFMemory) {
  FDK_ANA_HYB_FILTER filter = {};
  std::array<FIXP_DBL, 1024> lfMemory = {};

  EXPECT_EQ(FDKhybridAnalysisOpen_for_test(
                &filter, lfMemory.data(), static_cast<UINT>(sizeof(lfMemory)),
                nullptr, 0),
            0);
  EXPECT_EQ(FDKhybridAnalysisInit_for_test(&filter, THREE_TO_TEN, 3, 3, 1), 0);
}

TEST(FDKhybridAnalysisScaleStatesTest, RejectsNullHandle) {
  EXPECT_EQ(FDKhybridAnalysisScaleStates_for_test(nullptr, 1), 1);
}

TEST(FDKhybridAnalysisScaleStatesTest, ScalesLowAndHighFrequencyStates) {
  HybridAnalysisHarness harness;

  harness.Open();
  harness.lfMemory[0] = static_cast<FIXP_DBL>(3);
  harness.hfMemory[0] = static_cast<FIXP_DBL>(5);

  ASSERT_EQ(FDKhybridAnalysisInit_for_test(&harness.filter, THREE_TO_TEN, 71,
                                           71, 0),
            0);
  ASSERT_EQ(FDKhybridAnalysisScaleStates_for_test(&harness.filter, 1), 0);

  EXPECT_EQ(harness.lfMemory[0], static_cast<FIXP_DBL>(3 << 1));
  EXPECT_EQ(harness.hfMemory[0], static_cast<FIXP_DBL>(5 << 1));
}

TEST(FDKhybridAnalysisScaleStatesTest, SkipsHFScalingWithoutExtraBands) {
  HybridAnalysisHarness harness;

  harness.Open();
  harness.lfMemory[0] = static_cast<FIXP_DBL>(3);
  harness.hfMemory[0] = static_cast<FIXP_DBL>(5);

  ASSERT_EQ(FDKhybridAnalysisInit_for_test(&harness.filter, THREE_TO_TEN, 3, 3,
                                           0),
            0);
  ASSERT_EQ(FDKhybridAnalysisScaleStates_for_test(&harness.filter, 1), 0);

  EXPECT_EQ(harness.lfMemory[0], static_cast<FIXP_DBL>(3 << 1));
  EXPECT_EQ(harness.hfMemory[0], static_cast<FIXP_DBL>(5));
}

TEST(FDKhybridAnalysisApplyTest, UsesBufferedHfDataUntilDelayLineAdvances) {
  HybridAnalysisHarness harness;
  std::array<FIXP_DBL, 80> qmfReal = {};
  std::array<FIXP_DBL, 80> qmfImag = {};
  std::array<FIXP_DBL, 80> hybridReal = {};
  std::array<FIXP_DBL, 80> hybridImag = {};

  harness.Open();
  ASSERT_EQ(FDKhybridAnalysisInit_for_test(&harness.filter, THREE_TO_TEN, 71,
                                           71, 1),
            0);

  ASSERT_EQ(FDKhybridAnalysisApply_for_test(
                &harness.filter, qmfReal.data(), qmfImag.data(),
                hybridReal.data(), hybridImag.data()),
            0);

  EXPECT_EQ(harness.filter.bufferHFpos, 1);
  EXPECT_EQ(hybridReal[10], 0);
  EXPECT_EQ(hybridImag[10], 0);

  for (size_t i = 0; i < qmfReal.size(); ++i) {
    qmfReal[i] = static_cast<FIXP_DBL>(100 + i);
    qmfImag[i] = static_cast<FIXP_DBL>(200 + i);
  }
  harness.filter.hfMode = 1;

  ASSERT_EQ(FDKhybridAnalysisApply_for_test(
                &harness.filter, qmfReal.data(), qmfImag.data(),
                hybridReal.data(), hybridImag.data()),
            0);

  EXPECT_EQ(hybridReal[10], qmfReal[3]);
  EXPECT_EQ(hybridReal[11], qmfReal[4]);
  EXPECT_EQ(hybridImag[10], qmfImag[3]);
  EXPECT_EQ(hybridImag[11], qmfImag[4]);
}

TEST(FDKhybridAnalysisApplyTest, WrapsHFDelayLineWhenItFills) {
  HybridAnalysisHarness harness;
  std::array<FIXP_DBL, 80> qmfReal = {};
  std::array<FIXP_DBL, 80> qmfImag = {};
  std::array<FIXP_DBL, 80> hybridReal = {};
  std::array<FIXP_DBL, 80> hybridImag = {};

  harness.Open();
  ASSERT_EQ(FDKhybridAnalysisInit_for_test(&harness.filter, THREE_TO_TEN, 71,
                                           71, 1),
            0);

  for (size_t i = 0; i < qmfReal.size(); ++i) {
    qmfReal[i] = static_cast<FIXP_DBL>(100 + i);
    qmfImag[i] = static_cast<FIXP_DBL>(200 + i);
  }

  for (int i = 0; i < 6; ++i) {
    ASSERT_EQ(FDKhybridAnalysisApply_for_test(
                  &harness.filter, qmfReal.data(), qmfImag.data(),
                  hybridReal.data(), hybridImag.data()),
              0);
  }

  EXPECT_EQ(harness.filter.bufferHFpos, 0);
}

TEST(FDKhybridAnalysisApplyTest, SkipsHFBranchWithoutExtraBands) {
  HybridAnalysisHarness harness;
  std::array<FIXP_DBL, 13> qmfReal = {};
  std::array<FIXP_DBL, 13> qmfImag = {};
  std::array<FIXP_DBL, 80> hybridReal = {};
  std::array<FIXP_DBL, 80> hybridImag = {};

  harness.Open();
  ASSERT_EQ(FDKhybridAnalysisInit_for_test(&harness.filter, THREE_TO_TEN, 3, 3,
                                           0),
            0);

  FillRamp(qmfReal, static_cast<FIXP_DBL>(1));
  FillRamp(qmfImag, static_cast<FIXP_DBL>(101));

  ASSERT_EQ(FDKhybridAnalysisApply_for_test(
                &harness.filter, qmfReal.data(), qmfImag.data(),
                hybridReal.data(), hybridImag.data()),
            0);
  EXPECT_EQ(harness.filter.bufferHFpos, 0);
}

TEST(FDKhybridSynthesisInitTest, RejectsInvalidModeAndConfiguresSetup) {
  HybridSynthesisHarness harness;

  EXPECT_EQ(FDKhybridSynthesisInit_for_test(
                &harness.filter, static_cast<FDK_HYBRID_MODE>(99), 71, 71),
            -1);
  ASSERT_EQ(FDKhybridSynthesisInit_for_test(&harness.filter, THREE_TO_TEN, 71,
                                            71),
            0);
  EXPECT_EQ(harness.filter.pSetup->nrQmfBands, 3);
  EXPECT_EQ(harness.filter.nrBands, 71);
  EXPECT_EQ(harness.filter.cplxBands, 71);
}

TEST(FDKhybridSynthesisInitTest, AcceptsThreeToTwelveMode) {
  HybridSynthesisHarness harness;

  EXPECT_EQ(FDKhybridSynthesisInit_for_test(&harness.filter, THREE_TO_TWELVE, 71,
                                            71),
            0);
  EXPECT_EQ(harness.filter.pSetup->nrQmfBands, 3);
}

TEST(FDKhybridSynthesisInitTest, AcceptsThreeToSixteenMode) {
  HybridSynthesisHarness harness;

  EXPECT_EQ(FDKhybridSynthesisInit_for_test(&harness.filter, THREE_TO_SIXTEEN, 71,
                                            71),
            0);
  EXPECT_EQ(harness.filter.pSetup->nrQmfBands, 3);
}

TEST(FDKhybridSynthesisApplyTest, CopiesHighBandsAndCombinesLowBands) {
  HybridSynthesisHarness harness;
  std::array<FIXP_DBL, 80> hybridReal = {};
  std::array<FIXP_DBL, 80> hybridImag = {};
  std::array<FIXP_DBL, 80> qmfReal = {};
  std::array<FIXP_DBL, 80> qmfImag = {};

  ASSERT_EQ(FDKhybridSynthesisInit_for_test(&harness.filter, THREE_TO_TEN, 71,
                                            71),
            0);

  for (size_t i = 0; i < hybridReal.size(); ++i) {
    hybridReal[i] = static_cast<FIXP_DBL>(1000 + i);
    hybridImag[i] = static_cast<FIXP_DBL>(2000 + i);
  }

  FDKhybridSynthesisApply_for_test(&harness.filter, hybridReal.data(),
                                   hybridImag.data(), qmfReal.data(),
                                   qmfImag.data());

  EXPECT_EQ(qmfReal[3], hybridReal[10]);
  EXPECT_EQ(qmfReal[4], hybridReal[11]);
  EXPECT_EQ(qmfImag[3], hybridImag[10]);
  EXPECT_EQ(qmfImag[4], hybridImag[11]);
}

TEST(FDKhybridSynthesisApplyTest, LeavesHighBandsUntouchedWithoutExtraBands) {
  HybridSynthesisHarness harness;
  std::array<FIXP_DBL, 80> hybridReal = {};
  std::array<FIXP_DBL, 80> hybridImag = {};
  std::array<FIXP_DBL, 13> qmfReal = {};
  std::array<FIXP_DBL, 13> qmfImag = {};

  ASSERT_EQ(FDKhybridSynthesisInit_for_test(&harness.filter, THREE_TO_TEN, 3,
                                            3),
            0);

  for (size_t i = 0; i < hybridReal.size(); ++i) {
    hybridReal[i] = static_cast<FIXP_DBL>(1000 + i);
    hybridImag[i] = static_cast<FIXP_DBL>(2000 + i);
  }

  FDKhybridSynthesisApply_for_test(&harness.filter, hybridReal.data(),
                                   hybridImag.data(), qmfReal.data(),
                                   qmfImag.data());

  EXPECT_EQ(qmfReal[0], static_cast<FIXP_DBL>(6000));
}

TEST(KChannelFilteringTest, DispatchesValidModesAndRejectsUnknownConfig) {
  HybridAnalysisHarness harness;
  std::array<FIXP_DBL, 13> qmfReal = {};
  std::array<FIXP_DBL, 13> qmfImag = {};
  std::array<FIXP_DBL, 8> outReal = {};
  std::array<FIXP_DBL, 8> outImag = {};

  harness.Open();
  ASSERT_EQ(FDKhybridAnalysisInit_for_test(&harness.filter, THREE_TO_TEN, 71,
                                           71, 0),
            0);

  FillRamp(qmfReal, static_cast<FIXP_DBL>(1));
  FillRamp(qmfImag, static_cast<FIXP_DBL>(101));

  for (SCHAR config : std::array<SCHAR, 7>{2, -2, 4, -4, 8, -8, 0}) {
    outReal.fill(0);
    outImag.fill(0);

    const INT err = kChannelFiltering(qmfReal.data(), qmfImag.data(),
                                      harness.filter.pSetup->pReadIdxTable,
                                      outReal.data(), outImag.data(), config);
    if (config == 0) {
      EXPECT_EQ(err, -1);
    } else {
      EXPECT_EQ(err, 0);
    }
  }
}

