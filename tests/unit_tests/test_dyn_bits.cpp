#include <gtest/gtest.h>

#define FDKaacEnc_BCNew FDKaacEnc_BCNew_for_test
#define FDKaacEnc_BCClose FDKaacEnc_BCClose_for_test
#define FDKaacEnc_dynBitCount FDKaacEnc_dynBitCount_for_test
#include "../../libAACenc/src/dyn_bits.cpp"
#undef FDKaacEnc_BCNew
#undef FDKaacEnc_BCClose
#undef FDKaacEnc_dynBitCount

namespace {

void FillRow(INT row[CODE_BOOK_ESC_NDX + 1], const INT value) {
  for (int i = 0; i <= CODE_BOOK_ESC_NDX; ++i) {
    row[i] = value;
  }
}

void InitSingleSfbSection(SECTION_INFO* section, const INT sfbStart,
                          const INT codeBook, const INT sectionBits) {
  section->codeBook = codeBook;
  section->sfbStart = sfbStart;
  section->sfbCnt = 1;
  section->sectionBits = sectionBits;
}

TEST(DynBitsSideInfoTest, UsesHcrBitsForEscapedAndVirtualCodebooks) {
  SHORT side_info_tab[4] = {0, 11, 22, 33};
  SECTION_INFO section = {};
  section.sfbCnt = 2;

  section.codeBook = CODE_BOOK_ESC_NO;
  EXPECT_EQ(FDKaacEnc_getSideInfoBits(&section, side_info_tab, 1), 5);
  EXPECT_EQ(FDKaacEnc_getSideInfoBits(&section, side_info_tab, 0), 22);

  section.codeBook = 16;
  EXPECT_EQ(FDKaacEnc_getSideInfoBits(&section, side_info_tab, 1), 5);

  section.codeBook = CODE_BOOK_5_NO;
  EXPECT_EQ(FDKaacEnc_getSideInfoBits(&section, side_info_tab, 1), 22);
}

TEST(DynBitsLookupTest, FindsBestBooksAndClampsMergedLookupRows) {
  INT bc1[CODE_BOOK_ESC_NDX + 1];
  INT bc2[CODE_BOOK_ESC_NDX + 1];
  FillRow(bc1, INVALID_BITCOUNT);
  FillRow(bc2, INVALID_BITCOUNT);

  bc1[CODE_BOOK_3_NDX] = 4;
  bc1[CODE_BOOK_5_NDX] = 9;
  INT book = -1;
  EXPECT_EQ(FDKaacEnc_findBestBook(bc1, &book, 1), 4);
  EXPECT_EQ(book, CODE_BOOK_3_NDX);

  bc2[CODE_BOOK_3_NDX] = 11;
  bc1[CODE_BOOK_7_NDX] = 10;
  bc2[CODE_BOOK_7_NDX] = 5;
  EXPECT_EQ(FDKaacEnc_findMinMergeBits(bc1, bc2, 0), 15);

  bc1[CODE_BOOK_ZERO_NDX] = INVALID_BITCOUNT - 1;
  bc2[CODE_BOOK_ZERO_NDX] = 10;
  bc1[CODE_BOOK_1_NDX] = 4;
  bc2[CODE_BOOK_1_NDX] = 5;
  FDKaacEnc_mergeBitLookUp(bc1, bc2);
  EXPECT_EQ(bc1[CODE_BOOK_ZERO_NDX], INVALID_BITCOUNT);
  EXPECT_EQ(bc1[CODE_BOOK_1_NDX], 9);
}

TEST(DynBitsStage0Test, AssignsNoiseIntensityBestBookAndKeepsPresetSections) {
  INT bit_lookup[MAX_SFB_LONG][CODE_BOOK_ESC_NDX + 1] = {};
  SECTION_INFO sections[4] = {};
  INT noise[4] = {7, NO_NOISE_PNS, NO_NOISE_PNS, 3};
  INT is_book[4] = {0, CODE_BOOK_IS_OUT_OF_PHASE_NO, 0,
                    CODE_BOOK_IS_IN_PHASE_NO};

  for (int i = 0; i < 4; ++i) {
    FillRow(bit_lookup[i], 100);
    InitSingleSfbSection(&sections[i], i, -1, INVALID_BITCOUNT);
  }
  bit_lookup[2][CODE_BOOK_4_NDX] = 6;
  sections[3].codeBook = CODE_BOOK_7_NO;
  sections[3].sectionBits = 99;

  FDKaacEnc_gmStage0(sections, bit_lookup, 4, noise, is_book);

  EXPECT_EQ(sections[0].codeBook, CODE_BOOK_PNS_NO);
  EXPECT_EQ(sections[0].sectionBits, 0);
  EXPECT_EQ(sections[1].codeBook, CODE_BOOK_IS_OUT_OF_PHASE_NO);
  EXPECT_EQ(sections[1].sectionBits, 0);
  EXPECT_EQ(sections[2].codeBook, CODE_BOOK_4_NDX);
  EXPECT_EQ(sections[2].sectionBits, 6);
  EXPECT_EQ(sections[3].codeBook, CODE_BOOK_7_NO);
  EXPECT_EQ(sections[3].sectionBits, 99);
}

TEST(DynBitsStage1Test, MergesAdjacentSectionsWithTheSameCodebook) {
  INT bit_lookup[MAX_SFB_LONG][CODE_BOOK_ESC_NDX + 1] = {};
  SECTION_INFO sections[4] = {};
  SHORT side_info_tab[5] = {0, 10, 20, 30, 40};

  for (int i = 0; i < 4; ++i) {
    FillRow(bit_lookup[i], i + 1);
    InitSingleSfbSection(&sections[i], i, i < 2 ? CODE_BOOK_2_NO
                                                 : CODE_BOOK_3_NO,
                         i == 0 ? 10 : (i == 1 ? 5 : (i == 2 ? 7 : 4)));
  }

  FDKaacEnc_gmStage1(sections, bit_lookup, 4, side_info_tab, 0);

  EXPECT_EQ(sections[0].sfbCnt, 2);
  EXPECT_EQ(sections[0].sectionBits, 35);
  EXPECT_EQ(sections[1].sfbStart, 0);
  EXPECT_EQ(bit_lookup[0][CODE_BOOK_ZERO_NDX], 3);
  EXPECT_EQ(sections[2].sfbCnt, 2);
  EXPECT_EQ(sections[2].sectionBits, 31);
  EXPECT_EQ(sections[3].sfbStart, 2);
  EXPECT_EQ(bit_lookup[2][CODE_BOOK_ZERO_NDX], 7);
}

TEST(DynBitsMergeGainTest, CalculatesPositiveGainsAndRejectsPnsAndIntensity) {
  INT bit_lookup[MAX_SFB_LONG][CODE_BOOK_ESC_NDX + 1] = {};
  SECTION_INFO sections[2] = {};
  SHORT side_info_tab[3] = {0, 10, 5};

  for (int i = 0; i < 2; ++i) {
    FillRow(bit_lookup[i], 1000);
    bit_lookup[i][CODE_BOOK_2_NDX] = 10;
    InitSingleSfbSection(&sections[i], i, CODE_BOOK_2_NO, 100);
  }

  EXPECT_EQ(FDKaacEnc_CalcMergeGain(sections, bit_lookup, side_info_tab, 0, 1,
                                    0),
            175);

  sections[0].codeBook = CODE_BOOK_PNS_NO;
  EXPECT_EQ(FDKaacEnc_CalcMergeGain(sections, bit_lookup, side_info_tab, 0, 1,
                                    0),
            -1);

  sections[0].codeBook = CODE_BOOK_2_NO;
  sections[1].codeBook = CODE_BOOK_IS_IN_PHASE_NO;
  EXPECT_EQ(FDKaacEnc_CalcMergeGain(sections, bit_lookup, side_info_tab, 0, 1,
                                    0),
            -1);

  sections[0].codeBook = CODE_BOOK_IS_OUT_OF_PHASE_NO;
  sections[1].codeBook = CODE_BOOK_2_NO;
  EXPECT_EQ(FDKaacEnc_CalcMergeGain(sections, bit_lookup, side_info_tab, 0, 1,
                                    0),
            -1);

  sections[0].codeBook = CODE_BOOK_2_NO;
  sections[1].codeBook = CODE_BOOK_IS_OUT_OF_PHASE_NO;
  EXPECT_EQ(FDKaacEnc_CalcMergeGain(sections, bit_lookup, side_info_tab, 0, 1,
                                    0),
            -1);

  sections[0].codeBook = CODE_BOOK_IS_IN_PHASE_NO;
  sections[1].codeBook = CODE_BOOK_2_NO;
  EXPECT_EQ(FDKaacEnc_CalcMergeGain(sections, bit_lookup, side_info_tab, 0, 1,
                                    0),
            -1);
}

TEST(DynBitsStage2Test, GreedilyMergesTheBestPositiveGain) {
  INT bit_lookup[MAX_SFB_LONG][CODE_BOOK_ESC_NDX + 1] = {};
  INT merge_gain[MAX_SFB_LONG] = {};
  SECTION_INFO sections[4] = {};
  SHORT side_info_tab[5] = {0, 10, 4, 100, 120};

  for (int i = 0; i < 4; ++i) {
    FillRow(bit_lookup[i], 1000);
    InitSingleSfbSection(&sections[i], i, CODE_BOOK_1_NO + i,
                         (i == 1 || i == 2) ? 60 : 10);
  }
  bit_lookup[0][CODE_BOOK_1_NDX] = 100;
  bit_lookup[1][CODE_BOOK_1_NDX] = 1000;
  bit_lookup[1][CODE_BOOK_2_NDX] = 5;
  bit_lookup[2][CODE_BOOK_2_NDX] = 5;
  bit_lookup[2][CODE_BOOK_3_NDX] = 1000;
  bit_lookup[3][CODE_BOOK_3_NDX] = 100;

  FDKaacEnc_gmStage2(sections, merge_gain, bit_lookup, 4, side_info_tab, 0);

  EXPECT_EQ(sections[0].sfbCnt, 1);
  EXPECT_EQ(sections[1].sfbCnt, 2);
  EXPECT_EQ(sections[1].sectionBits, 14);
  EXPECT_EQ(sections[2].sfbStart, 1);
  EXPECT_EQ(sections[3].sfbCnt, 1);
}

TEST(DynBitsScalefactorCountTest, HandlesNullScalefactorsAndIntensitySections) {
  SECTION_DATA section_data = {};
  UINT max_value[MAX_SFB_LONG] = {};
  INT scalefac[MAX_SFB_LONG] = {};
  INT is_scale[MAX_SFB_LONG] = {};

  section_data.scalefacBits = 42;
  FDKaacEnc_scfCount(nullptr, max_value, &section_data, is_scale);
  EXPECT_EQ(section_data.scalefacBits, 0);

  section_data = {};
  section_data.noOfSections = 4;
  section_data.huffsection[0] = {CODE_BOOK_ZERO_NO, 0, 1, 0};
  section_data.huffsection[1] = {CODE_BOOK_5_NO, 1, 3, 0};
  section_data.huffsection[2] = {CODE_BOOK_PNS_NO, 4, 1, 0};
  section_data.huffsection[3] = {CODE_BOOK_IS_IN_PHASE_NO, 5, 2, 0};
  max_value[1] = 3;
  max_value[2] = 0;
  max_value[3] = 2;
  scalefac[1] = 20;
  scalefac[2] = 18;
  scalefac[3] = 22;
  is_scale[5] = 2;
  is_scale[6] = -1;

  FDKaacEnc_scfCount(scalefac, max_value, &section_data, is_scale);

  const INT expected = FDKaacEnc_bitCountScalefactorDelta(0) +
                       FDKaacEnc_bitCountScalefactorDelta(0) +
                       FDKaacEnc_bitCountScalefactorDelta(-2) +
                       FDKaacEnc_bitCountScalefactorDelta(2) +
                       FDKaacEnc_bitCountScalefactorDelta(-3);
  EXPECT_EQ(section_data.firstScf, 1);
  EXPECT_EQ(section_data.scalefacBits, expected);
}

TEST(DynBitsScalefactorCountTest, CountsSkippedZeroBandsAcrossALookaheadRun) {
  SECTION_DATA section_data = {};
  UINT max_value[MAX_SFB_LONG] = {};
  INT scalefac[MAX_SFB_LONG] = {};
  INT is_scale[MAX_SFB_LONG] = {};

  section_data.noOfSections = 1;
  section_data.huffsection[0] = {CODE_BOOK_5_NO, 0, 5, 0};
  max_value[0] = 1;
  max_value[1] = 0;
  max_value[2] = 0;
  max_value[3] = 1;
  max_value[4] = 0;
  scalefac[0] = 75;
  scalefac[1] = 50;
  scalefac[2] = 40;
  scalefac[3] = 20;
  scalefac[4] = 10;

  FDKaacEnc_scfCount(scalefac, max_value, &section_data, is_scale);

  const INT expected = FDKaacEnc_bitCountScalefactorDelta(0) +
                       FDKaacEnc_bitCountScalefactorDelta(0) +
                       FDKaacEnc_bitCountScalefactorDelta(0) +
                       FDKaacEnc_bitCountScalefactorDelta(55) +
                       FDKaacEnc_bitCountScalefactorDelta(0);
  EXPECT_EQ(section_data.scalefacBits, expected);
}

TEST(DynBitsScalefactorCountTest, CountsFarSkippedBandsAcrossLaterSections) {
  SECTION_DATA section_data = {};
  UINT max_value[MAX_SFB_LONG] = {};
  INT scalefac[MAX_SFB_LONG] = {};
  INT is_scale[MAX_SFB_LONG] = {};

  section_data.noOfSections = 3;
  section_data.huffsection[0] = {CODE_BOOK_5_NO, 0, 2, 0};
  section_data.huffsection[1] = {CODE_BOOK_PNS_NO, 2, 1, 0};
  section_data.huffsection[2] = {CODE_BOOK_6_NO, 3, 2, 0};
  max_value[0] = 1;
  max_value[1] = 0;
  max_value[3] = 0;
  max_value[4] = 1;
  scalefac[0] = 75;
  scalefac[1] = 50;
  scalefac[3] = 20;
  scalefac[4] = -20;

  FDKaacEnc_scfCount(scalefac, max_value, &section_data, is_scale);

  const INT expected = FDKaacEnc_bitCountScalefactorDelta(0) +
                       FDKaacEnc_bitCountScalefactorDelta(25) +
                       FDKaacEnc_bitCountScalefactorDelta(30) +
                       FDKaacEnc_bitCountScalefactorDelta(40);
  EXPECT_EQ(section_data.scalefacBits, expected);
}

TEST(DynBitsNoiseCountTest, CountsInitialPcmValueAndSubsequentDeltas) {
  SECTION_DATA section_data = {};
  INT noise[MAX_SFB_LONG] = {};

  section_data.noOfSections = 3;
  section_data.huffsection[0] = {CODE_BOOK_PNS_NO, 0, 2, 0};
  section_data.huffsection[1] = {CODE_BOOK_5_NO, 2, 1, 0};
  section_data.huffsection[2] = {CODE_BOOK_PNS_NO, 3, 1, 0};
  noise[0] = 10;
  noise[1] = 13;
  noise[3] = 8;

  FDKaacEnc_noiseCount(&section_data, noise);

  const INT expected = PNS_PCM_BITS + FDKaacEnc_bitCountScalefactorDelta(3) +
                       FDKaacEnc_bitCountScalefactorDelta(-5);
  EXPECT_EQ(section_data.noiseNrgBits, expected);
}

TEST(DynBitsNoiselessCounterTest, BuildsSectionsForShortWindowsAndPnsBands) {
  SECTION_DATA section_data = {};
  INT merge_gain[MAX_SFB_LONG] = {};
  INT bit_lookup[MAX_SFB_LONG][CODE_BOOK_ESC_NDX + 1] = {};
  SHORT quant_spectrum[8] = {};
  UINT max_value[2] = {};
  INT sfb_offset[3] = {0, 4, 8};
  INT noise[2] = {NO_NOISE_PNS, 6};
  INT is_book[2] = {};

  section_data.sfbCnt = 2;
  section_data.sfbPerGroup = 2;
  section_data.maxSfbPerGroup = 0;
  const INT long_side_info_block_types[] = {LONG_WINDOW, START_WINDOW,
                                            STOP_WINDOW, 99};
  for (const INT block_type : long_side_info_block_types) {
    FDKaacEnc_noiselessCounter(&section_data, merge_gain, bit_lookup,
                               quant_spectrum, max_value, sfb_offset,
                               block_type, noise, is_book, 0);
    EXPECT_EQ(section_data.noOfSections, 0);
  }

  section_data.sfbCnt = 2;
  section_data.sfbPerGroup = 2;
  section_data.maxSfbPerGroup = 2;
  FDKaacEnc_noiselessCounter(&section_data, merge_gain, bit_lookup,
                             quant_spectrum, max_value, sfb_offset,
                             SHORT_WINDOW, noise, is_book, 1);

  ASSERT_EQ(section_data.noOfSections, 2);
  EXPECT_EQ(section_data.huffsection[0].codeBook, CODE_BOOK_ZERO_NO);
  EXPECT_EQ(section_data.huffsection[1].codeBook, CODE_BOOK_PNS_NO);
  EXPECT_EQ(section_data.huffsection[1].sectionBits, 0);
  EXPECT_GT(section_data.sideInfoBits, 0);
}

TEST(DynBitsNoiselessCounterTest, KeepsIntensitySectionsOutOfHuffmanBits) {
  SECTION_DATA section_data = {};
  INT merge_gain[MAX_SFB_LONG] = {};
  INT bit_lookup[MAX_SFB_LONG][CODE_BOOK_ESC_NDX + 1] = {};
  SHORT quant_spectrum[8] = {};
  UINT max_value[2] = {};
  INT sfb_offset[3] = {0, 4, 8};
  INT noise[2] = {NO_NOISE_PNS, NO_NOISE_PNS};
  INT is_book[2] = {CODE_BOOK_IS_OUT_OF_PHASE_NO, CODE_BOOK_IS_IN_PHASE_NO};

  section_data.sfbCnt = 2;
  section_data.sfbPerGroup = 2;
  section_data.maxSfbPerGroup = 2;
  FDKaacEnc_noiselessCounter(&section_data, merge_gain, bit_lookup,
                             quant_spectrum, max_value, sfb_offset,
                             LONG_WINDOW, noise, is_book, 0);

  ASSERT_EQ(section_data.noOfSections, 2);
  EXPECT_EQ(section_data.huffsection[0].codeBook, CODE_BOOK_IS_OUT_OF_PHASE_NO);
  EXPECT_EQ(section_data.huffsection[1].codeBook, CODE_BOOK_IS_IN_PHASE_NO);
  EXPECT_EQ(section_data.huffsection[0].sectionBits, 0);
  EXPECT_EQ(section_data.huffsection[1].sectionBits, 0);
  EXPECT_EQ(section_data.huffmanBits, 0);
}

TEST(DynBitsPublicEntryTest, AggregatesNoiselessScaleFactorAndNoiseBits) {
  BITCNTR_STATE state = {};
  INT bit_lookup[MAX_SFB_LONG][CODE_BOOK_ESC_NDX + 1] = {};
  INT merge_gain[MAX_SFB_LONG] = {};
  SHORT quant_spectrum[16] = {};
  UINT max_value[4] = {};
  INT scalefac[4] = {10, 10, 10, 10};
  INT noise[4] = {NO_NOISE_PNS, NO_NOISE_PNS, NO_NOISE_PNS, NO_NOISE_PNS};
  INT is_book[4] = {};
  INT is_scale[4] = {};
  INT sfb_offset[5] = {0, 4, 8, 12, 16};
  SECTION_DATA section_data = {};

  state.bitLookUp = &bit_lookup[0][0];
  state.mergeGainLookUp = merge_gain;

  const INT bits = FDKaacEnc_dynBitCount_for_test(
      &state, quant_spectrum, max_value, scalefac, LONG_WINDOW, 4, 4, 4,
      sfb_offset, &section_data, noise, is_book, is_scale, AC_ER_VCB11);

  EXPECT_EQ(section_data.blockType, LONG_WINDOW);
  EXPECT_EQ(section_data.noOfGroups, 1);
  EXPECT_EQ(bits, section_data.huffmanBits + section_data.sideInfoBits +
                      section_data.scalefacBits + section_data.noiseNrgBits);
  EXPECT_EQ(section_data.huffmanBits, 0);
  EXPECT_EQ(section_data.noiseNrgBits, 0);
  EXPECT_GT(section_data.sideInfoBits, 0);

  section_data = {};
  const INT bits_without_vcb11 = FDKaacEnc_dynBitCount_for_test(
      &state, quant_spectrum, max_value, scalefac, LONG_WINDOW, 4, 4, 4,
      sfb_offset, &section_data, noise, is_book, is_scale, 0);
  EXPECT_EQ(bits_without_vcb11,
            section_data.huffmanBits + section_data.sideInfoBits +
                section_data.scalefacBits + section_data.noiseNrgBits);
}

TEST(DynBitsBitCounterStateTest, OpensAndClosesRamBackedState) {
  BITCNTR_STATE* state = nullptr;
  FIXP_DBL* dynamic_ram = GetAACdynamic_RAM();
  ASSERT_NE(dynamic_ram, nullptr);

  EXPECT_EQ(FDKaacEnc_BCNew_for_test(
                &state, reinterpret_cast<UCHAR*>(dynamic_ram)),
            0);
  ASSERT_NE(state, nullptr);
  EXPECT_NE(state->bitLookUp, nullptr);
  EXPECT_NE(state->mergeGainLookUp, nullptr);

  FDKaacEnc_BCClose_for_test(&state);
  EXPECT_EQ(state, nullptr);
  FDKaacEnc_BCClose_for_test(&state);

  FreeAACdynamic_RAM(&dynamic_ram);
  EXPECT_EQ(dynamic_ram, nullptr);
}

}  // namespace
