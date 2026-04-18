#include <algorithm>
#include <array>

#include <gtest/gtest.h>

#include "sacenc_dmx_tdom_enh.h"

namespace {

class EnhancedTimeDmxHandle {
 public:
  explicit EnhancedTimeDmxHandle(INT frameLength) {
    EXPECT_EQ(fdk_sacenc_open_enhancedTimeDomainDmx(&handle_, frameLength),
              SACENC_OK);
  }

  ~EnhancedTimeDmxHandle() {
    if (handle_ != nullptr) {
      EXPECT_EQ(fdk_sacenc_close_enhancedTimeDomainDmx(&handle_), SACENC_OK);
    }
  }

  HANDLE_ENHANCED_TIME_DOMAIN_DMX get() const { return handle_; }

 private:
  HANDLE_ENHANCED_TIME_DOMAIN_DMX handle_ = nullptr;
};

constexpr FIXP_DBL kUnityGain = FL2FXCONST_DBL(0.5f);
constexpr INT kUnityGainScale = 1;

const std::array<FIXP_DBL, 2> kInputGains = {kUnityGain, kUnityGain};

}  // namespace

TEST(SacencEnhancedTimeDmxLifecycleTest, OpenRejectsNullHandlePointer) {
  EXPECT_EQ(fdk_sacenc_open_enhancedTimeDomainDmx(nullptr, 8),
            SACENC_INVALID_HANDLE);
}

TEST(SacencEnhancedTimeDmxLifecycleTest, OpenAndCloseClearHandle) {
  HANDLE_ENHANCED_TIME_DOMAIN_DMX handle = nullptr;

  ASSERT_EQ(fdk_sacenc_open_enhancedTimeDomainDmx(&handle, 8), SACENC_OK);
  ASSERT_NE(handle, nullptr);

  EXPECT_EQ(fdk_sacenc_close_enhancedTimeDomainDmx(&handle), SACENC_OK);
  EXPECT_EQ(handle, nullptr);
}

TEST(SacencEnhancedTimeDmxLifecycleTest, CloseRejectsNullPointer) {
  EXPECT_EQ(fdk_sacenc_close_enhancedTimeDomainDmx(nullptr),
            SACENC_INVALID_HANDLE);
}

TEST(SacencEnhancedTimeDmxLifecycleTest, CloseAcceptsEmptyHandle) {
  HANDLE_ENHANCED_TIME_DOMAIN_DMX handle = nullptr;

  EXPECT_EQ(fdk_sacenc_close_enhancedTimeDomainDmx(&handle), SACENC_OK);
}

TEST(SacencEnhancedTimeDmxInitTest, RejectsNullHandle) {
  EXPECT_EQ(fdk_sacenc_init_enhancedTimeDomainDmx(
                nullptr, kInputGains.data(), kUnityGainScale, kUnityGain,
                kUnityGainScale, 8),
            SACENC_INVALID_HANDLE);
}

TEST(SacencEnhancedTimeDmxInitTest, RejectsFrameLengthAboveOpenCapacity) {
  EnhancedTimeDmxHandle dmx(4);

  ASSERT_NE(dmx.get(), nullptr);
  EXPECT_EQ(fdk_sacenc_init_enhancedTimeDomainDmx(
                dmx.get(), kInputGains.data(), kUnityGainScale, kUnityGain,
                kUnityGainScale, 5),
            SACENC_INIT_ERROR);
}

TEST(SacencEnhancedTimeDmxInitTest, InitializesAtOpenCapacity) {
  EnhancedTimeDmxHandle dmx(8);

  ASSERT_NE(dmx.get(), nullptr);
  EXPECT_EQ(fdk_sacenc_init_enhancedTimeDomainDmx(
                dmx.get(), kInputGains.data(), kUnityGainScale, kUnityGain,
                kUnityGainScale, 8),
            SACENC_OK);
}

TEST(SacencEnhancedTimeDmxApplyTest, RejectsNullHandle) {
  const std::array<INT_PCM, 4> left = {1, 2, 3, 4};
  const std::array<INT_PCM, 4> right = {4, 3, 2, 1};
  std::array<INT_PCM, 4> output = {};
  const INT_PCM *input[2] = {left.data(), right.data()};

  EXPECT_EQ(fdk_sacenc_apply_enhancedTimeDomainDmx(nullptr, input,
                                                   output.data(), 0),
            SACENC_INVALID_HANDLE);
}

TEST(SacencEnhancedTimeDmxApplyTest, RejectsNullInputArray) {
  EnhancedTimeDmxHandle dmx(4);
  std::array<INT_PCM, 4> output = {};

  ASSERT_NE(dmx.get(), nullptr);
  EXPECT_EQ(fdk_sacenc_apply_enhancedTimeDomainDmx(dmx.get(), nullptr,
                                                   output.data(), 0),
            SACENC_INVALID_HANDLE);
}

TEST(SacencEnhancedTimeDmxApplyTest, RejectsNullLeftInput) {
  EnhancedTimeDmxHandle dmx(4);
  const std::array<INT_PCM, 4> left = {1, 2, 3, 4};
  const std::array<INT_PCM, 4> right = {4, 3, 2, 1};
  std::array<INT_PCM, 4> output = {};
  const INT_PCM *missingLeft[2] = {nullptr, right.data()};

  ASSERT_NE(dmx.get(), nullptr);
  EXPECT_EQ(fdk_sacenc_apply_enhancedTimeDomainDmx(dmx.get(), missingLeft,
                                                   output.data(), 0),
            SACENC_INVALID_HANDLE);
}

TEST(SacencEnhancedTimeDmxApplyTest, RejectsNullRightInput) {
  EnhancedTimeDmxHandle dmx(4);
  const std::array<INT_PCM, 4> left = {1, 2, 3, 4};
  const std::array<INT_PCM, 4> right = {4, 3, 2, 1};
  std::array<INT_PCM, 4> output = {};
  const INT_PCM *missingRight[2] = {left.data(), nullptr};

  ASSERT_NE(dmx.get(), nullptr);
  EXPECT_EQ(fdk_sacenc_apply_enhancedTimeDomainDmx(dmx.get(), missingRight,
                                                   output.data(), 0),
            SACENC_INVALID_HANDLE);
}

TEST(SacencEnhancedTimeDmxApplyTest, RejectsNullOutput) {
  EnhancedTimeDmxHandle dmx(4);
  const std::array<INT_PCM, 4> left = {1, 2, 3, 4};
  const std::array<INT_PCM, 4> right = {4, 3, 2, 1};
  const INT_PCM *input[2] = {left.data(), right.data()};

  ASSERT_NE(dmx.get(), nullptr);
  EXPECT_EQ(fdk_sacenc_apply_enhancedTimeDomainDmx(dmx.get(), input,
                                                   nullptr, 0),
            SACENC_INVALID_HANDLE);
}

TEST(SacencEnhancedTimeDmxApplyTest, DownmixesInitializedStereoFrame) {
  EnhancedTimeDmxHandle dmx(8);
  const std::array<INT_PCM, 8> left = {100, 200, 300, 400,
                                      500, 600, 700, 800};
  const std::array<INT_PCM, 8> right = {800, 700, 600, 500,
                                       400, 300, 200, 100};
  const INT_PCM *input[2] = {left.data(), right.data()};
  std::array<INT_PCM, 8> output = {};

  ASSERT_EQ(fdk_sacenc_init_enhancedTimeDomainDmx(
                dmx.get(), kInputGains.data(), kUnityGainScale, kUnityGain,
                kUnityGainScale, static_cast<INT>(left.size())),
            SACENC_OK);

  ASSERT_EQ(fdk_sacenc_apply_enhancedTimeDomainDmx(dmx.get(), input,
                                                   output.data(), 0),
            SACENC_OK);

  EXPECT_TRUE(std::all_of(output.begin(), output.end(),
                          [](INT_PCM sample) { return sample > 0; }));
}

TEST(SacencEnhancedTimeDmxApplyTest, HandlesSingleSampleFrame) {
  EnhancedTimeDmxHandle dmx(1);
  const std::array<INT_PCM, 1> left = {512};
  const std::array<INT_PCM, 1> right = {256};
  const INT_PCM *input[2] = {left.data(), right.data()};
  std::array<INT_PCM, 1> output = {};

  ASSERT_EQ(fdk_sacenc_init_enhancedTimeDomainDmx(
                dmx.get(), kInputGains.data(), kUnityGainScale, kUnityGain,
                kUnityGainScale, static_cast<INT>(left.size())),
            SACENC_OK);

  EXPECT_EQ(fdk_sacenc_apply_enhancedTimeDomainDmx(dmx.get(), input,
                                                   output.data(), 0),
            SACENC_OK);
  EXPECT_GT(output[0], 0);
}
