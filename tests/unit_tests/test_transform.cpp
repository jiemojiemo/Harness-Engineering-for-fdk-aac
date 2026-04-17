#include <algorithm>
#include <array>

#include <gtest/gtest.h>

#include "psy_const.h"
#include "transform.h"

INT FDKaacEnc_ShortWindowExponentsMatch(const SHORT mdctDataE[8]);

namespace {

template <size_t N>
bool AllZeroPrefix(const std::array<FIXP_DBL, N> &values, size_t count) {
  return std::all_of(values.begin(), values.begin() + count,
                     [](FIXP_DBL value) { return value == (FIXP_DBL)0; });
}

template <size_t N>
bool AnyNonZero(const std::array<FIXP_DBL, N> &values) {
  return std::any_of(values.begin(), values.end(),
                     [](FIXP_DBL value) { return value != (FIXP_DBL)0; });
}

struct MdctFixture {
  mdct_t state;
  std::array<FIXP_DBL, MAX_INPUT_BUFFER_SIZE> overlap{};

  MdctFixture() { mdct_init(&state, overlap.data(), overlap.size()); }
};

template <size_t N>
std::array<INT_PCM, N> ZeroTimeData() {
  return {};
}

}  // namespace

TEST(FDKaacEncTransformRealTest, ReturnsZeroForLongWindowZeroInput) {
  MdctFixture fixture;
  auto timeData = ZeroTimeData<2048>();
  std::array<FIXP_DBL, 1024> mdctData{};
  INT prevWindowShape = KBD_WINDOW;
  INT mdctDataE = -1;

  const INT result = FDKaacEnc_Transform_Real(
      timeData.data(), mdctData.data(), LONG_WINDOW, SINE_WINDOW,
      &prevWindowShape, &fixture.state, 1024, &mdctDataE, 0);

  EXPECT_EQ(result, 0);
  EXPECT_EQ(prevWindowShape, SINE_WINDOW);
}

TEST(FDKaacEncTransformRealTest, ReturnsZeroForShortWindowZeroInput) {
  MdctFixture fixture;
  auto timeData = ZeroTimeData<2048>();
  std::array<FIXP_DBL, 1024> mdctData{};
  INT prevWindowShape = KBD_WINDOW;
  INT mdctDataE = -1;

  const INT result = FDKaacEnc_Transform_Real(
      timeData.data(), mdctData.data(), SHORT_WINDOW, SINE_WINDOW,
      &prevWindowShape, &fixture.state, 1024, &mdctDataE, 0);

  EXPECT_EQ(result, 0);
  EXPECT_EQ(prevWindowShape, SINE_WINDOW);
}

TEST(FDKaacEncTransformRealTest, RejectsInvalidBlockType) {
  MdctFixture fixture;
  auto timeData = ZeroTimeData<2048>();
  std::array<FIXP_DBL, 1024> mdctData{};
  INT prevWindowShape = KBD_WINDOW;
  INT mdctDataE = -1;

  const INT result = FDKaacEnc_Transform_Real(
      timeData.data(), mdctData.data(), WRONG_WINDOW, SINE_WINDOW,
      &prevWindowShape, &fixture.state, 1024, &mdctDataE, 0);

  EXPECT_EQ(result, -1);
}

TEST(FDKaacEncTransformRealTest, AcceptsShortWindowWithLowOverlapShape) {
  MdctFixture fixture;
  constexpr int kNoInSamples = 1024;
  constexpr int kShortTransformLength = kNoInSamples / 8;
  constexpr int kShortInputOffset =
      (kNoInSamples - kShortTransformLength) / 2;
  std::array<INT_PCM, 2048> timeData{};
  std::fill(timeData.begin() + kShortInputOffset,
            timeData.begin() + kShortInputOffset + kShortTransformLength,
            32767);
  std::array<FIXP_DBL, 1024> mdctData{};
  INT prevWindowShape = KBD_WINDOW;
  INT mdctDataE = -1;

  const INT result = FDKaacEnc_Transform_Real(
      timeData.data(), mdctData.data(), SHORT_WINDOW, LOL_WINDOW,
      &prevWindowShape, &fixture.state, 1024, &mdctDataE, 0);

  EXPECT_EQ(result, 0);
  EXPECT_EQ(prevWindowShape, LOL_WINDOW);
  EXPECT_TRUE(AnyNonZero(mdctData));
}

TEST(ShortWindowExponentMatchTest, ReturnsTrueWhenAllExponentsMatch) {
  const SHORT mdctDataE[8] = {9, 9, 9, 9, 9, 9, 9, 9};

  EXPECT_EQ(FDKaacEnc_ShortWindowExponentsMatch(mdctDataE), 1);
}

TEST(ShortWindowExponentMatchTest, ReturnsFalseWhenAnyAdjacentExponentDiffers) {
  const std::array<std::array<SHORT, 8>, 7> cases = {{
      {{10, 9, 9, 9, 9, 9, 9, 9}},
      {{9, 10, 9, 9, 9, 9, 9, 9}},
      {{9, 9, 10, 9, 9, 9, 9, 9}},
      {{9, 9, 9, 10, 9, 9, 9, 9}},
      {{9, 9, 9, 9, 10, 9, 9, 9}},
      {{9, 9, 9, 9, 9, 10, 9, 9}},
      {{9, 9, 9, 9, 9, 9, 10, 9}},
  }};

  for (const auto &mdctDataE : cases) {
    EXPECT_EQ(FDKaacEnc_ShortWindowExponentsMatch(mdctDataE.data()), 0);
  }
}

TEST(FDKaacEncTransformRealTest, AcceptsStopWindowWithLowOverlapShape) {
  MdctFixture fixture;
  auto timeData = ZeroTimeData<2048>();
  std::array<FIXP_DBL, 1024> mdctData{};
  INT prevWindowShape = KBD_WINDOW;
  INT mdctDataE = -1;

  const INT result = FDKaacEnc_Transform_Real(
      timeData.data(), mdctData.data(), STOP_WINDOW, LOL_WINDOW,
      &prevWindowShape, &fixture.state, 1024, &mdctDataE, 0);

  EXPECT_EQ(result, 0);
  EXPECT_EQ(prevWindowShape, LOL_WINDOW);
}

TEST(FDKaacEncTransformRealTest, AcceptsStartWindowWithLowOverlapShape) {
  MdctFixture fixture;
  auto timeData = ZeroTimeData<2048>();
  std::array<FIXP_DBL, 1024> mdctData{};
  INT prevWindowShape = KBD_WINDOW;
  INT mdctDataE = -1;

  const INT result = FDKaacEnc_Transform_Real(
      timeData.data(), mdctData.data(), START_WINDOW, LOL_WINDOW,
      &prevWindowShape, &fixture.state, 1024, &mdctDataE, 0);

  EXPECT_EQ(result, 0);
  EXPECT_EQ(prevWindowShape, LOL_WINDOW);
}

template <int kFrameLength>
void ExpectEldTransformSucceedsForZeroInput() {
  MdctFixture fixture;
  auto timeData = ZeroTimeData<kFrameLength * 2>();
  std::array<FIXP_DBL, kFrameLength * 3 / 2> overlapAddBuffer{};
  std::array<FIXP_DBL, kFrameLength> mdctData{};
  INT prevWindowShape = KBD_WINDOW;
  std::array<INT, 1> mdctDataE = {-1};

  const INT result = FDKaacEnc_Transform_Real_Eld(
      timeData.data(), mdctData.data(), LONG_WINDOW, SINE_WINDOW,
      &prevWindowShape, kFrameLength, mdctDataE.data(), 0,
      overlapAddBuffer.data());

  EXPECT_EQ(result, 0);
  EXPECT_EQ(prevWindowShape, SINE_WINDOW);
  EXPECT_TRUE(AllZeroPrefix(mdctData, kFrameLength));
}

TEST(FDKaacEncTransformRealEldTest, SupportsAllLowDelayFrameLengths) {
  ExpectEldTransformSucceedsForZeroInput<512>();
  ExpectEldTransformSucceedsForZeroInput<480>();
  ExpectEldTransformSucceedsForZeroInput<256>();
  ExpectEldTransformSucceedsForZeroInput<240>();
  ExpectEldTransformSucceedsForZeroInput<128>();
  ExpectEldTransformSucceedsForZeroInput<120>();
}

TEST(FDKaacEncTransformRealEldTest, RejectsInvalidBlockType) {
  MdctFixture fixture;
  auto timeData = ZeroTimeData<1024>();
  std::array<FIXP_DBL, 768> overlapAddBuffer{};
  std::array<FIXP_DBL, 512> mdctData{};
  INT prevWindowShape = KBD_WINDOW;
  std::array<INT, 1> mdctDataE = {-1};

  const INT result = FDKaacEnc_Transform_Real_Eld(
      timeData.data(), mdctData.data(), SHORT_WINDOW, SINE_WINDOW,
      &prevWindowShape, 512, mdctDataE.data(), 0, overlapAddBuffer.data());

  EXPECT_EQ(result, -1);
}

TEST(FDKaacEncTransformRealEldTest, RejectsUnsupportedFrameLength) {
  MdctFixture fixture;
  auto timeData = ZeroTimeData<2000>();
  std::array<FIXP_DBL, 1500> overlapAddBuffer{};
  std::array<FIXP_DBL, 1000> mdctData{};
  INT prevWindowShape = KBD_WINDOW;
  std::array<INT, 1> mdctDataE = {-1};

  const INT result = FDKaacEnc_Transform_Real_Eld(
      timeData.data(), mdctData.data(), LONG_WINDOW, SINE_WINDOW,
      &prevWindowShape, 1000, mdctDataE.data(), 0, overlapAddBuffer.data());

  EXPECT_EQ(result, -1);
}
