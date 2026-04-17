#include <gtest/gtest.h>

#include "block.h"

namespace {

struct BitStreamBuilder {
  std::array<UCHAR, 32> buffer = {};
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

FDK_BITSTREAM MakeBitstream(UCHAR *buffer, UINT validBits) {
  FDK_BITSTREAM bitstream;
  FDKinitBitStream(&bitstream, buffer, 1, validBits);
  return bitstream;
}

USHORT Leaf(UINT value) { return static_cast<USHORT>((value << 2) | 1); }

USHORT LeafWithPushback(UINT value) {
  return static_cast<USHORT>((value << 2) | 3);
}

USHORT NextIndex(UINT index) { return static_cast<USHORT>(index << 2); }

CAacDecoderChannelInfo MakeLongBlockChannelInfo(CAacDecoderDynamicData *dynData,
                                                FIXP_DBL *spectrum = nullptr) {
  CAacDecoderChannelInfo channelInfo = {};
  channelInfo.pDynData = dynData;
  channelInfo.pSpectralCoefficient = spectrum;
  channelInfo.granuleLength = 8;
  channelInfo.icsInfo.WindowSequence = BLOCK_LONG;
  channelInfo.icsInfo.WindowGroups = 1;
  channelInfo.icsInfo.WindowGroupLength[0] = 1;
  return channelInfo;
}

SamplingRateInfo MakeLongBlockSamplingRateInfo() {
  static const SHORT bandOffsets[] = {0, 2, 4, 6, 8, 10, 12, 14, 16};

  SamplingRateInfo info = {};
  info.ScaleFactorBands_Long = bandOffsets;
  info.NumberOfScaleFactorBands_Long = 8;
  return info;
}

}  // namespace

TEST(GetScaleFromValueTest, ReturnsZeroForZeroValue) {
  EXPECT_EQ(GetScaleFromValue(0, 0), 0);
}

TEST(GetScaleFromValueTest, ReturnsScaleForNonZeroValue) {
  const int scale = GetScaleFromValue(FL2FXCONST_DBL(0.5), 0);

  EXPECT_EQ(scale, -5);
}

TEST(CBlockGetEscapeTest, ReturnsInputUnchangedWhenMagnitudeIsNotEscapeValue) {
  BitStreamBuilder bits;
  FDK_BITSTREAM reader = bits.MakeReader();

  EXPECT_EQ(CBlock_GetEscape(&reader, 7), 7);
  EXPECT_EQ(CBlock_GetEscape(&reader, -15), -15);
}

TEST(CBlockGetEscapeTest, DecodesPositiveAndNegativeEscapeSequences) {
  BitStreamBuilder positiveBits;
  positiveBits.Write(0, 1);
  positiveBits.Write(3, 4);
  FDK_BITSTREAM positiveReader = positiveBits.MakeReader();

  BitStreamBuilder negativeBits;
  negativeBits.Write(0, 1);
  negativeBits.Write(2, 4);
  FDK_BITSTREAM negativeReader = negativeBits.MakeReader();

  EXPECT_EQ(CBlock_GetEscape(&positiveReader, 16), 19);
  EXPECT_EQ(CBlock_GetEscape(&negativeReader, -16), -18);
}

TEST(CBlockGetEscapeTest, ClampsWhenEscapePrefixExceedsMaximumLength) {
  BitStreamBuilder bits;
  for (int i = 0; i < 9; ++i) {
    bits.Write(1, 1);
  }
  FDK_BITSTREAM reader = bits.MakeReader();

  EXPECT_EQ(CBlock_GetEscape(&reader, 16), MAX_QUANTIZED_VALUE + 1);
}

TEST(CBlockDecodeHuffmanWordTest, DecodesLeafFromRootTable) {
  USHORT codeBook[][HuffmanEntries] = {
      {Leaf(7), Leaf(0), Leaf(0), Leaf(0)},
  };
  CodeBookDescription description = {codeBook, 1, 0, 0};
  UCHAR buffer[] = {0x00};
  FDK_BITSTREAM bitstream = MakeBitstream(buffer, 2);

  const int value = CBlock_DecodeHuffmanWord(&bitstream, &description);

  EXPECT_EQ(value, 7);
}

TEST(CBlockDecodeHuffmanWordTest, FollowsContinuationToNextTable) {
  USHORT codeBook[][HuffmanEntries] = {
      {NextIndex(1), Leaf(0), Leaf(0), Leaf(0)},
      {Leaf(0), Leaf(0), Leaf(5), Leaf(0)},
  };
  CodeBookDescription description = {codeBook, 1, 0, 0};
  UCHAR buffer[] = {0x20};
  FDK_BITSTREAM bitstream = MakeBitstream(buffer, 4);

  const int value = CBlock_DecodeHuffmanWord(&bitstream, &description);

  EXPECT_EQ(value, 5);
}

TEST(CBlockDecodeHuffmanWordTest, DecodesLeafThatPushesBackOneBit) {
  USHORT codeBook[][HuffmanEntries] = {
      {Leaf(0), LeafWithPushback(6), Leaf(0), Leaf(0)},
  };
  CodeBookDescription description = {codeBook, 1, 0, 0};
  UCHAR buffer[] = {0x40};
  FDK_BITSTREAM bitstream = MakeBitstream(buffer, 2);

  const int value = CBlock_DecodeHuffmanWord(&bitstream, &description);

  EXPECT_EQ(value, 6);
}

TEST(CBlockDecodeHuffmanWordCBTest, DecodesLeafFromRootTable) {
  USHORT codeBook[][HuffmanEntries] = {
      {Leaf(4), Leaf(0), Leaf(0), Leaf(0)},
  };
  UCHAR buffer[] = {0x00};
  FDK_BITSTREAM bitstream = MakeBitstream(buffer, 2);

  const int value = CBlock_DecodeHuffmanWordCB(&bitstream, codeBook);

  EXPECT_EQ(value, 4);
}

TEST(CBlockDecodeHuffmanWordCBTest, FollowsContinuationToNextTable) {
  USHORT codeBook[][HuffmanEntries] = {
      {NextIndex(1), Leaf(0), Leaf(0), Leaf(0)},
      {Leaf(0), Leaf(0), Leaf(9), Leaf(0)},
  };
  UCHAR buffer[] = {0x20};
  FDK_BITSTREAM bitstream = MakeBitstream(buffer, 4);

  const int value = CBlock_DecodeHuffmanWordCB(&bitstream, codeBook);

  EXPECT_EQ(value, 9);
}

TEST(CBlockDecodeHuffmanWordCBTest, DecodesLeafThatPushesBackOneBit) {
  USHORT codeBook[][HuffmanEntries] = {
      {Leaf(0), LeafWithPushback(3), Leaf(0), Leaf(0)},
  };
  UCHAR buffer[] = {0x40};
  FDK_BITSTREAM bitstream = MakeBitstream(buffer, 2);

  const int value = CBlock_DecodeHuffmanWordCB(&bitstream, codeBook);

  EXPECT_EQ(value, 3);
}

TEST(CBlockScaleSpectralDataTest, ScalesBandsUsingWindowMaximumAndBandOffsets) {
  CAacDecoderChannelInfo channelInfo{};
  CAacDecoderDynamicData dynData{};
  channelInfo.pDynData = &dynData;
  channelInfo.pSpectralCoefficient = reinterpret_cast<SPECTRAL_PTR>(
      static_cast<FIXP_DBL *>(nullptr));
  channelInfo.granuleLength = 16;
  channelInfo.icsInfo.WindowSequence = BLOCK_LONG;
  channelInfo.icsInfo.WindowGroups = 1;
  channelInfo.icsInfo.WindowGroupLength[0] = 1;

  std::array<FIXP_DBL, 16> spectrum = {
      4000, 4004, 4008, 4012, 4016, 4020, 4024, 4028,
      8000, 8004, 8008, 8012, 0,    0,    0,    0};
  channelInfo.pSpectralCoefficient = spectrum.data();

  dynData.aSfbScale[0] = 3;
  dynData.aSfbScale[1] = 5;

  const SHORT bandOffsets[] = {0, 8, 12};
  SamplingRateInfo samplingRateInfo{};
  samplingRateInfo.ScaleFactorBands_Long = bandOffsets;

  CBlock_ScaleSpectralData(&channelInfo, 2, &samplingRateInfo);

  EXPECT_EQ(channelInfo.specScale[0], 5);
  EXPECT_EQ(spectrum[0], 1000);
  EXPECT_EQ(spectrum[7], 1007);
  EXPECT_EQ(spectrum[8], 8000);
  EXPECT_EQ(spectrum[11], 8012);
}

TEST(CBlockReadScaleFactorDataTest,
     SkipsUsacFirstBandDeltaAndAppliesZeroCodebookBands) {
  CAacDecoderDynamicData dynData = {};
  CAacDecoderChannelInfo channelInfo = MakeLongBlockChannelInfo(&dynData);
  BitStreamBuilder bits;
  FDK_BITSTREAM reader = bits.MakeReader();

  channelInfo.icsInfo.MaxSfBands = 2;
  channelInfo.pDynData->RawDataInfo.GlobalGain = 110;
  channelInfo.pDynData->aCodeBook[0] = ESCBOOK;
  channelInfo.pDynData->aCodeBook[1] = ZERO_HCB;

  ASSERT_EQ(CBlock_ReadScaleFactorData(&channelInfo, &reader, AC_USAC),
            AAC_DEC_OK);
  EXPECT_EQ(channelInfo.pDynData->aScaleFactor[0], 10);
  EXPECT_EQ(channelInfo.pDynData->aScaleFactor[1], 0);
}

TEST(CBlockReadScaleFactorDataTest, RejectsNoiseHcbForUsacSyntax) {
  CAacDecoderDynamicData dynData = {};
  CAacDecoderChannelInfo channelInfo = MakeLongBlockChannelInfo(&dynData);
  BitStreamBuilder bits;
  FDK_BITSTREAM reader = bits.MakeReader();

  channelInfo.icsInfo.MaxSfBands = 1;
  channelInfo.pDynData->aCodeBook[0] = NOISE_HCB;

  EXPECT_EQ(CBlock_ReadScaleFactorData(&channelInfo, &reader, AC_USAC),
            AAC_DEC_PARSE_ERROR);
}

TEST(CBlockReadSectionDataTest, StoresSingleLongSectionCodebook) {
  CAacDecoderDynamicData dynData = {};
  CAacDecoderChannelInfo channelInfo = MakeLongBlockChannelInfo(&dynData);
  const SamplingRateInfo samplingRateInfo = MakeLongBlockSamplingRateInfo();
  BitStreamBuilder bits;
  FDK_BITSTREAM reader = bits.MakeReader();

  channelInfo.icsInfo.MaxSfBands = 4;
  channelInfo.icsInfo.TotalSfBands = 4;

  bits.Write(ZERO_HCB, 4);
  bits.Write(4, 5);
  reader = bits.MakeReader();

  ASSERT_EQ(CBlock_ReadSectionData(&reader, &channelInfo, &samplingRateInfo, 0),
            AAC_DEC_OK);
  EXPECT_EQ(channelInfo.pDynData->aCodeBook[0], ZERO_HCB);
  EXPECT_EQ(channelInfo.pDynData->aCodeBook[3], ZERO_HCB);
}

TEST(CBlockReadSectionDataTest, RejectsIntensityCodebookWithoutCommonWindow) {
  CAacDecoderDynamicData dynData = {};
  CAacDecoderChannelInfo channelInfo = MakeLongBlockChannelInfo(&dynData);
  const SamplingRateInfo samplingRateInfo = MakeLongBlockSamplingRateInfo();
  BitStreamBuilder bits;
  FDK_BITSTREAM reader = bits.MakeReader();

  channelInfo.icsInfo.MaxSfBands = 1;
  channelInfo.icsInfo.TotalSfBands = 1;
  channelInfo.pDynData->RawDataInfo.CommonWindow = 0;

  bits.Write(INTENSITY_HCB, 4);
  bits.Write(1, 5);
  reader = bits.MakeReader();

  EXPECT_EQ(CBlock_ReadSectionData(&reader, &channelInfo, &samplingRateInfo, 0),
            AAC_DEC_INVALID_CODE_BOOK);
}

TEST(CBlockReadSectionDataTest, RejectsScaleFactorCodebookForErHcr) {
  CAacDecoderDynamicData dynData = {};
  CAacDecoderChannelInfo channelInfo = MakeLongBlockChannelInfo(&dynData);
  const SamplingRateInfo samplingRateInfo = MakeLongBlockSamplingRateInfo();
  BitStreamBuilder bits;
  FDK_BITSTREAM reader = bits.MakeReader();

  channelInfo.icsInfo.MaxSfBands = 1;
  channelInfo.icsInfo.TotalSfBands = 1;

  bits.Write(BOOKSCL, 5);
  bits.Write(1, 5);
  reader = bits.MakeReader();

  EXPECT_EQ(CBlock_ReadSectionData(&reader, &channelInfo, &samplingRateInfo,
                                   AC_ER_VCB11 | AC_ER_HCR),
            AAC_DEC_INVALID_CODE_BOOK);
  EXPECT_EQ(channelInfo.pDynData->specificTo.aac.numberSection, 0);
}
