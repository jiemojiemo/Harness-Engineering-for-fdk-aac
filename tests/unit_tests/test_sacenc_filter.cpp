#include <array>

#include <gtest/gtest.h>

#include "sacenc_filter.h"

namespace {

class DcFilterHandle {
 public:
  DcFilterHandle() { EXPECT_EQ(fdk_sacenc_createDCFilter(&handle_), SACENC_OK); }

  ~DcFilterHandle() {
    if (handle_ != nullptr) {
      EXPECT_EQ(fdk_sacenc_destroyDCFilter(&handle_), SACENC_OK);
    }
  }

  HANDLE_DC_FILTER get() const { return handle_; }

 private:
  HANDLE_DC_FILTER handle_ = nullptr;
};

}  // namespace

TEST(SacencFilterTest, CreateRejectsNullHandlePointer) {
  EXPECT_EQ(fdk_sacenc_createDCFilter(nullptr), SACENC_INVALID_HANDLE);
}

TEST(SacencFilterTest, InitComputesStateForPositiveSampleRate) {
  DcFilterHandle filter;
  const std::array<INT_PCM, 3> input = {0, 1024, 1024};
  std::array<INT_PCM, 3> output = {};

  ASSERT_NE(filter.get(), nullptr);
  EXPECT_EQ(fdk_sacenc_initDCFilter(filter.get(), 48000), SACENC_OK);
  ASSERT_EQ(fdk_sacenc_applyDCFilter(filter.get(), input.data(), output.data(),
                                     static_cast<INT>(input.size())),
            SACENC_OK);
  EXPECT_NE(output[1], 0);
}

TEST(SacencFilterTest, InitHandlesVerySmallSampleRate) {
  DcFilterHandle filter;

  ASSERT_NE(filter.get(), nullptr);
  EXPECT_EQ(fdk_sacenc_initDCFilter(filter.get(), 1), SACENC_OK);
}

TEST(SacencFilterTest, DestroyAcceptsNullAndClearsAllocatedHandle) {
  HANDLE_DC_FILTER filter = nullptr;

  EXPECT_EQ(fdk_sacenc_destroyDCFilter(nullptr), SACENC_OK);
  EXPECT_EQ(fdk_sacenc_destroyDCFilter(&filter), SACENC_OK);

  ASSERT_EQ(fdk_sacenc_createDCFilter(&filter), SACENC_OK);
  ASSERT_NE(filter, nullptr);

  EXPECT_EQ(fdk_sacenc_destroyDCFilter(&filter), SACENC_OK);
  EXPECT_EQ(filter, nullptr);
}

TEST(SacencFilterTest, ApplyRejectsMissingHandleInputOrOutput) {
  DcFilterHandle filter;
  const std::array<INT_PCM, 2> input = {0, 0};
  std::array<INT_PCM, 2> output = {};

  EXPECT_EQ(fdk_sacenc_applyDCFilter(nullptr, input.data(), output.data(),
                                     static_cast<INT>(input.size())),
            SACENC_INVALID_HANDLE);
  EXPECT_EQ(fdk_sacenc_applyDCFilter(filter.get(), nullptr, output.data(),
                                     static_cast<INT>(input.size())),
            SACENC_INVALID_HANDLE);
  EXPECT_EQ(fdk_sacenc_applyDCFilter(filter.get(), input.data(), nullptr,
                                     static_cast<INT>(input.size())),
            SACENC_INVALID_HANDLE);
}

TEST(SacencFilterTest, ApplyKeepsZeroSignalSilent) {
  DcFilterHandle filter;
  const std::array<INT_PCM, 4> input = {0, 0, 0, 0};
  std::array<INT_PCM, 4> output = {1, 1, 1, 1};

  ASSERT_EQ(fdk_sacenc_initDCFilter(filter.get(), 48000), SACENC_OK);
  ASSERT_EQ(fdk_sacenc_applyDCFilter(filter.get(), input.data(), output.data(),
                                     static_cast<INT>(input.size())),
            SACENC_OK);

  EXPECT_EQ(output[0], 0);
  EXPECT_EQ(output[1], 0);
  EXPECT_EQ(output[2], 0);
  EXPECT_EQ(output[3], 0);
}

TEST(SacencFilterTest, ApplyEmitsFiniteResponseForStepSignal) {
  DcFilterHandle filter;
  const std::array<INT_PCM, 4> input = {0, 1024, 1024, 1024};
  std::array<INT_PCM, 4> output = {};

  ASSERT_EQ(fdk_sacenc_initDCFilter(filter.get(), 48000), SACENC_OK);
  ASSERT_EQ(fdk_sacenc_applyDCFilter(filter.get(), input.data(), output.data(),
                                     static_cast<INT>(input.size())),
            SACENC_OK);

  EXPECT_EQ(output[0], 0);
  EXPECT_GT(output[1], 0);
  EXPECT_GT(output[2], 0);
  EXPECT_GT(output[3], 0);
  EXPECT_GE(output[1], output[2]);
  EXPECT_GE(output[2], output[3]);
}

TEST(SacencFilterTest, ApplyHandlesSingleSampleWithoutEnteringLoop) {
  DcFilterHandle filter;
  const std::array<INT_PCM, 1> input = {512};
  std::array<INT_PCM, 1> output = {};

  ASSERT_EQ(fdk_sacenc_initDCFilter(filter.get(), 48000), SACENC_OK);
  ASSERT_EQ(fdk_sacenc_applyDCFilter(filter.get(), input.data(), output.data(),
                                     static_cast<INT>(input.size())),
            SACENC_OK);

  EXPECT_NE(output[0], 0);
}
