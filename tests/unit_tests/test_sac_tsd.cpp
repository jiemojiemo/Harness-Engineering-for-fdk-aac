#include <array>

#include <gtest/gtest.h>

#include "../../libSACdec/src/sac_tsd.h"
#include "../../libSACdec/src/sac_tsd_internal.h"

namespace {

struct BitStreamBuilder {
  std::array<UCHAR, 64> buffer = {};
  FDK_BITSTREAM writer = {};

  BitStreamBuilder() {
    FDKinitBitStream(&writer, buffer.data(), buffer.size(), 0, BS_WRITER);
  }

  void Write(UINT value, UINT bits) { FDKwriteBits(&writer, value, bits); }

  FDK_BITSTREAM MakeReader() {
    FDK_BITSTREAM reader;
    FDKinitBitStream(&reader, buffer.data(), buffer.size(),
                     FDKgetValidBits(&writer), BS_READER);
    return reader;
  }
};

}  // namespace

TEST(SacTsdMathTest, Longmult1PropagatesCarryAcrossWords) {
  USHORT multiplicand[] = {0xFFFF, 0x0001, 0x0000};
  USHORT product[] = {0, 0, 0};

  longmult1(multiplicand, 2, product, 3);

  EXPECT_EQ(product[0], 0xFFFE);
  EXPECT_EQ(product[1], 0x0003);
  EXPECT_EQ(product[2], 0x0000);
}

TEST(SacTsdMathTest, LongdivHandlesZeroAndNonZeroPartialWords) {
  USHORT dividend[] = {0x0001, 0x0000};
  USHORT quotient[] = {0xFFFF, 0xFFFF};
  USHORT remainder = 0;

  longdiv(dividend, 2, quotient, &remainder, 2);

  EXPECT_EQ(quotient[1], 0x0000);
  EXPECT_EQ(quotient[0], 0x0000);
  EXPECT_EQ(remainder, 0x0001);
}

TEST(SacTsdMathTest, LongsubBorrowsIntoHigherWords) {
  USHORT minuend[] = {0x0000, 0x0001, 0x0001};
  USHORT subtrahend[] = {0x0001};

  longsub(minuend, subtrahend, 3, 1);

  EXPECT_EQ(minuend[0], 0xFFFF);
  EXPECT_EQ(minuend[1], 0x0000);
  EXPECT_EQ(minuend[2], 0x0001);
}

TEST(SacTsdMathTest, LongcompareReturnsOneOnlyWhenLeftIsNotSmaller) {
  USHORT larger[] = {0x0001, 0x0002};
  USHORT smaller[] = {0x0000, 0x0002};
  USHORT greatest[] = {0x0000, 0x0003};

  EXPECT_EQ(longcompare(larger, smaller, 2), 1);
  EXPECT_EQ(longcompare(larger, greatest, 2), 0);
}

TEST(TsdReadTest, RejectsUnsupportedSlotCount) {
  BitStreamBuilder bits;
  FDK_BITSTREAM reader = bits.MakeReader();
  TSD_DATA tsdData = {};

  EXPECT_EQ(TsdRead(&reader, 48, &tsdData), 1);
}

TEST(TsdReadTest, ReturnsEarlyWhenDisabledForSixtyFourSlots) {
  BitStreamBuilder bits;
  bits.Write(0, 1);
  FDK_BITSTREAM reader = bits.MakeReader();
  TSD_DATA tsdData = {};
  tsdData.bsTsdEnable = 1;

  EXPECT_EQ(TsdRead(&reader, 64, &tsdData), 0);
  EXPECT_EQ(tsdData.bsTsdEnable, 0);
}

TEST(TsdReadTest, DecodesEarliestTransientForZeroCombinatorialWord) {
  BitStreamBuilder bits;
  bits.Write(1, 1);
  bits.Write(0, 4);
  bits.Write(0, 5);
  bits.Write(5, 3);
  FDK_BITSTREAM reader = bits.MakeReader();
  TSD_DATA tsdData = {};

  ASSERT_EQ(TsdRead(&reader, 32, &tsdData), 0);
  EXPECT_EQ(tsdData.bsTsdEnable, 1);
  EXPECT_EQ(tsdData.numSlots, 32);
  EXPECT_EQ(tsdData.bsTsdTrPhaseData[0], 5);
  EXPECT_EQ(tsdData.bsTsdTrPhaseData[31], -1);
}

TEST(TsdReadTest, DecodesLatestTransientForLargestSingleSlotWord) {
  BitStreamBuilder bits;
  bits.Write(1, 1);
  bits.Write(0, 4);
  bits.Write(31, 5);
  bits.Write(3, 3);
  FDK_BITSTREAM reader = bits.MakeReader();
  TSD_DATA tsdData = {};

  ASSERT_EQ(TsdRead(&reader, 32, &tsdData), 0);
  EXPECT_EQ(tsdData.bsTsdTrPhaseData[0], -1);
  EXPECT_EQ(tsdData.bsTsdTrPhaseData[31], 3);
}

TEST(TsdReadTest, ReadsMultiWordCodewordSegmentsForSixtyFourSlots) {
  BitStreamBuilder bits;
  bits.Write(1, 1);
  bits.Write(31, 5);
  bits.Write(0, 13);
  bits.Write(0, 16);
  bits.Write(0, 16);
  bits.Write(0, 16);
  for (int slot = 0; slot < 32; ++slot) {
    bits.Write(1, 3);
  }
  FDK_BITSTREAM reader = bits.MakeReader();
  TSD_DATA tsdData = {};

  ASSERT_EQ(TsdRead(&reader, 64, &tsdData), 0);
  EXPECT_EQ(tsdData.numSlots, 64);
  for (int slot = 0; slot < 32; ++slot) {
    EXPECT_EQ(tsdData.bsTsdTrPhaseData[slot], 1);
  }
  for (int slot = 32; slot < 64; ++slot) {
    EXPECT_EQ(tsdData.bsTsdTrPhaseData[slot], -1);
  }
}

TEST(TsdGenerateNonTrTest, UsesDirectInputWhenCurrentSlotIsNotTransient) {
  TSD_DATA tsdData = {};
  tsdData.bsTsdTrPhaseData[2] = -1;
  std::array<FIXP_DBL, 10> directReal = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
  std::array<FIXP_DBL, 10> directImag = {9, 8, 7, 6, 5, 4, 3, 2, 1, 0};
  std::array<FIXP_DBL, 10> nonTrReal = {};
  std::array<FIXP_DBL, 10> nonTrImag = {};
  FIXP_DBL *decorrInReal = nullptr;
  FIXP_DBL *decorrInImag = nullptr;

  TsdGenerateNonTr(10, &tsdData, 2, directReal.data(), directImag.data(),
                   nonTrReal.data(), nonTrImag.data(), &decorrInReal,
                   &decorrInImag);

  EXPECT_EQ(decorrInReal, directReal.data());
  EXPECT_EQ(decorrInImag, directImag.data());
}

TEST(TsdGenerateNonTrTest, CopiesLowBandsAndZerosHighBandsForTransientSlots) {
  TSD_DATA tsdData = {};
  tsdData.bsTsdTrPhaseData[0] = 4;
  std::array<FIXP_DBL, 10> directReal = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
  std::array<FIXP_DBL, 10> directImag = {9, 8, 7, 6, 5, 4, 3, 2, 1, 0};
  std::array<FIXP_DBL, 10> nonTrReal = {};
  std::array<FIXP_DBL, 10> nonTrImag = {};
  FIXP_DBL *decorrInReal = nullptr;
  FIXP_DBL *decorrInImag = nullptr;

  TsdGenerateNonTr(10, &tsdData, 0, directReal.data(), directImag.data(),
                   nonTrReal.data(), nonTrImag.data(), &decorrInReal,
                   &decorrInImag);

  EXPECT_EQ(decorrInReal, nonTrReal.data());
  EXPECT_EQ(decorrInImag, nonTrImag.data());
  for (int band = 0; band < TSD_START_BAND; ++band) {
    EXPECT_EQ(nonTrReal[band], directReal[band]);
    EXPECT_EQ(nonTrImag[band], directImag[band]);
  }
  for (int band = TSD_START_BAND; band < 10; ++band) {
    EXPECT_EQ(nonTrReal[band], 0);
    EXPECT_EQ(nonTrImag[band], 0);
  }
}

TEST(TsdApplyTest, LeavesNonTransientSlotsUntouchedAndWrapsTimeSlotIndex) {
  TSD_DATA tsdData = {};
  tsdData.bsTsdTrPhaseData[63] = -1;
  int ts = 63;
  std::array<FIXP_DBL, 10> directReal = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
  std::array<FIXP_DBL, 10> directImag = {9, 8, 7, 6, 5, 4, 3, 2, 1, 0};
  std::array<FIXP_DBL, 10> nonTrReal = {10, 11, 12, 13, 14, 15, 16, 17, 18, 19};
  std::array<FIXP_DBL, 10> nonTrImag = {19, 18, 17, 16, 15, 14, 13, 12, 11, 10};
  const auto originalReal = nonTrReal;
  const auto originalImag = nonTrImag;

  TsdApply(10, &tsdData, &ts, directReal.data(), directImag.data(),
           nonTrReal.data(), nonTrImag.data());

  EXPECT_EQ(nonTrReal, originalReal);
  EXPECT_EQ(nonTrImag, originalImag);
  EXPECT_EQ(ts, 0);
}

TEST(TsdApplyTest, AddsTransientSignalAboveStartBand) {
  TSD_DATA tsdData = {};
  tsdData.bsTsdTrPhaseData[0] = 0;
  int ts = 0;
  std::array<FIXP_DBL, 10> directReal = {0, 1, 2, 3, 4, 5, 6, 64, 32, 16};
  std::array<FIXP_DBL, 10> directImag = {0, 1, 2, 3, 4, 5, 6,  8,  4,  2};
  std::array<FIXP_DBL, 10> nonTrReal = {10, 11, 12, 13, 14, 15, 16, 17, 18, 19};
  std::array<FIXP_DBL, 10> nonTrImag = {19, 18, 17, 16, 15, 14, 13, 12, 11, 10};

  TsdApply(10, &tsdData, &ts, directReal.data(), directImag.data(),
           nonTrReal.data(), nonTrImag.data());

  for (int band = 0; band < TSD_START_BAND; ++band) {
    EXPECT_EQ(nonTrReal[band], 10 + band);
    EXPECT_EQ(nonTrImag[band], 19 - band);
  }
  EXPECT_NE(nonTrReal[TSD_START_BAND], 17);
  EXPECT_NE(nonTrImag[TSD_START_BAND], 12);
  EXPECT_EQ(ts, 1);
}
