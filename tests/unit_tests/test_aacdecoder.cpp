#include <array>

#include <gtest/gtest.h>

#include "aacdecoder.h"
#include "aacdecoder_lib.h"

#define CAacDecoder_SyncQmfMode CAacDecoder_SyncQmfMode_for_test
#define CAacDecoder_SignalInterruption CAacDecoder_SignalInterruption_for_test
#define CAacDecoder_AncDataInit CAacDecoder_AncDataInit_for_test
#define CAacDecoder_AncDataGet CAacDecoder_AncDataGet_for_test
#define CAacDecoder_PrepareCrossFade CAacDecoder_PrepareCrossFade_for_test
#define CAacDecoder_ApplyCrossFade CAacDecoder_ApplyCrossFade_for_test
#define CAacDecoder_PreRollExtensionPayloadParse \
  CAacDecoder_PreRollExtensionPayloadParse_for_test
#define CAacDecoder_Open CAacDecoder_Open_for_test
#define CAacDecoder_CtrlCFGChange CAacDecoder_CtrlCFGChange_for_test
#define CAacDecoder_FreeMem CAacDecoder_FreeMem_for_test
#define CAacDecoder_Close CAacDecoder_Close_for_test
#define CAacDecoder_Init CAacDecoder_Init_for_test
#define CAacDecoder_DecodeFrame CAacDecoder_DecodeFrame_for_test
#define CAacDecoder_GetStreamInfo CAacDecoder_GetStreamInfo_for_test
void CAacDecoder_Close_for_test(HANDLE_AACDECODER self);
#include "../../libAACdec/src/aacdecoder.cpp"
#undef CAacDecoder_SyncQmfMode
#undef CAacDecoder_SignalInterruption
#undef CAacDecoder_AncDataInit
#undef CAacDecoder_AncDataGet
#undef CAacDecoder_PrepareCrossFade
#undef CAacDecoder_ApplyCrossFade
#undef CAacDecoder_PreRollExtensionPayloadParse
#undef CAacDecoder_Open
#undef CAacDecoder_CtrlCFGChange
#undef CAacDecoder_FreeMem
#undef CAacDecoder_Close
#undef CAacDecoder_Init
#undef CAacDecoder_DecodeFrame
#undef CAacDecoder_GetStreamInfo

namespace {

constexpr int kElementTableSize =
    (3 * ((8) * 2) + (((8) * 2)) / 2 + 4 * (1) + 1);

FDK_BITSTREAM MakeReader(const std::array<UCHAR, 8> &buffer, UINT validBits) {
  FDK_BITSTREAM reader = {};
  FDKinitBitStream(&reader, const_cast<UCHAR *>(buffer.data()), buffer.size(),
                   validBits, BS_READER);
  return reader;
}

struct BitWriter {
  std::array<UCHAR, 32> buffer = {};
  FDK_BITSTREAM writer = {};

  BitWriter() {
    FDKinitBitStream(&writer, buffer.data(), buffer.size(), 0, BS_WRITER);
  }

  void Write(UINT value, UINT bits) { FDKwriteBits(&writer, value, bits); }

  FDK_BITSTREAM Reader() {
    FDK_BITSTREAM reader = {};
    FDKinitBitStream(&reader, buffer.data(), buffer.size(),
                     FDKgetValidBits(&writer), BS_READER);
    return reader;
  }
};

class CoreAacDecoderTest : public ::testing::Test {
 protected:
  void SetUp() override { decoder_ = CAacDecoder_Open(TT_MP4_RAW); }

  void TearDown() override { CAacDecoder_Close(decoder_); }

  HANDLE_AACDECODER decoder_ = nullptr;
};

class PublicAacDecoderTest : public ::testing::Test {
 protected:
  void SetUp() override { decoder_ = aacDecoder_Open(TT_MP4_RAW, 2); }

  void TearDown() override { aacDecoder_Close(decoder_); }

  HANDLE_AACDECODER decoder_ = nullptr;
};

TEST(AacDecoderAncDataInitTest, RejectsNegativeBufferSize) {
  CAncData ancData = {};
  std::array<UCHAR, 4> buffer = {};

  const AAC_DECODER_ERROR result =
      CAacDecoder_AncDataInit(&ancData, buffer.data(), -1);

  EXPECT_EQ(result, AAC_DEC_ANC_DATA_ERROR);
}

TEST(AacDecoderAncDataInitTest, ResetsOffsetsAndElementCount) {
  CAncData ancData = {};
  std::array<UCHAR, 4> buffer = {};
  ancData.nrElements = 3;
  ancData.offset[0] = 1;
  ancData.offset[1] = 2;
  ancData.offset[2] = 3;

  const AAC_DECODER_ERROR result =
      CAacDecoder_AncDataInit(&ancData, buffer.data(), buffer.size());

  EXPECT_EQ(result, AAC_DEC_OK);
  EXPECT_EQ(ancData.buffer, buffer.data());
  EXPECT_EQ(ancData.bufferSize, static_cast<int>(buffer.size()));
  EXPECT_EQ(ancData.nrElements, 0);
  for (int offset : ancData.offset) {
    EXPECT_EQ(offset, 0);
  }
}

TEST(AacDecoderAncDataGetTest, ReturnsRequestedElementSpan) {
  CAncData ancData = {};
  std::array<UCHAR, 6> buffer = {1, 2, 3, 4, 5, 6};
  ancData.buffer = buffer.data();
  ancData.bufferSize = buffer.size();
  ancData.nrElements = 2;
  ancData.offset[0] = 1;
  ancData.offset[1] = 4;
  ancData.offset[2] = 6;
  UCHAR *ptr = reinterpret_cast<UCHAR *>(0x1);
  int size = -1;

  const AAC_DECODER_ERROR result =
      CAacDecoder_AncDataGet(&ancData, 1, &ptr, &size);

  EXPECT_EQ(result, AAC_DEC_OK);
  EXPECT_EQ(ptr, buffer.data() + 4);
  EXPECT_EQ(size, 2);
}

TEST(AacDecoderAncDataGetTest, ReturnsNullForOutOfRangeIndex) {
  CAncData ancData = {};
  std::array<UCHAR, 4> buffer = {1, 2, 3, 4};
  ancData.buffer = buffer.data();
  ancData.bufferSize = buffer.size();
  ancData.nrElements = 1;
  ancData.offset[0] = 0;
  ancData.offset[1] = 4;
  UCHAR *ptr = reinterpret_cast<UCHAR *>(0x1);
  int size = -1;

  const AAC_DECODER_ERROR result =
      CAacDecoder_AncDataGet(&ancData, 1, &ptr, &size);

  EXPECT_EQ(result, AAC_DEC_OK);
  EXPECT_EQ(ptr, nullptr);
  EXPECT_EQ(size, 0);
}

TEST(AacDecoderElementChannelsTest, MapsSupportedElementTypesAndUnknowns) {
  EXPECT_EQ(CAacDecoder_GetELChannels(ID_USAC_CPE, 1), 1);
  EXPECT_EQ(CAacDecoder_GetELChannels(ID_USAC_CPE, 0), 2);
  EXPECT_EQ(CAacDecoder_GetELChannels(ID_CPE, 0), 2);
  EXPECT_EQ(CAacDecoder_GetELChannels(ID_SCE, 0), 1);
  EXPECT_EQ(CAacDecoder_GetELChannels(ID_LFE, 0), 1);
  EXPECT_EQ(CAacDecoder_GetELChannels(ID_NONE, 0), 0);
}

TEST(AacDecoderAncDataParseTest, CopiesElementBytesAndTracksOffsets) {
  CAncData ancData = {};
  std::array<UCHAR, 4> out = {};
  std::array<UCHAR, 8> bytes = {0x12, 0x34, 0xab};
  FDK_BITSTREAM reader = MakeReader(bytes, 24);
  ASSERT_EQ(CAacDecoder_AncDataInit(&ancData, out.data(), out.size()),
            AAC_DEC_OK);

  const AAC_DECODER_ERROR result =
      CAacDecoder_AncDataParse(&ancData, &reader, 3);

  EXPECT_EQ(result, AAC_DEC_OK);
  EXPECT_EQ(ancData.nrElements, 1);
  EXPECT_EQ(ancData.offset[1], 3);
  EXPECT_EQ(out[0], 0x12);
  EXPECT_EQ(out[1], 0x34);
  EXPECT_EQ(out[2], 0xab);
  EXPECT_EQ(FDKgetValidBits(&reader), 0U);
}

TEST(AacDecoderAncDataParseTest, SkipsBytesWithoutExternalBuffer) {
  CAncData ancData = {};
  std::array<UCHAR, 8> bytes = {0x11, 0x22};
  FDK_BITSTREAM reader = MakeReader(bytes, 16);

  const AAC_DECODER_ERROR result =
      CAacDecoder_AncDataParse(&ancData, &reader, 2);

  EXPECT_EQ(result, AAC_DEC_OK);
  EXPECT_EQ(ancData.nrElements, 0);
  EXPECT_EQ(FDKgetValidBits(&reader), 0U);
}

TEST(AacDecoderAncDataParseTest, ReportsCapacityErrorsAndSkipsInput) {
  CAncData ancData = {};
  std::array<UCHAR, 1> out = {};
  std::array<UCHAR, 8> bytes = {0x11, 0x22};
  FDK_BITSTREAM reader = MakeReader(bytes, 16);
  ASSERT_EQ(CAacDecoder_AncDataInit(&ancData, out.data(), out.size()),
            AAC_DEC_OK);

  EXPECT_EQ(CAacDecoder_AncDataParse(&ancData, &reader, 2),
            AAC_DEC_TOO_SMALL_ANC_BUFFER);
  EXPECT_EQ(ancData.nrElements, 0);
  EXPECT_EQ(FDKgetValidBits(&reader), 0U);

  std::array<UCHAR, 8> nextBytes = {0x33};
  reader = MakeReader(nextBytes, 8);
  ancData.buffer = nextBytes.data();
  ancData.bufferSize = nextBytes.size();
  ancData.nrElements = 7;
  ancData.offset[7] = 0;

  EXPECT_EQ(CAacDecoder_AncDataParse(&ancData, &reader, 1),
            AAC_DEC_TOO_MANY_ANC_ELEMENTS);
  EXPECT_EQ(ancData.nrElements, 7);
  EXPECT_EQ(FDKgetValidBits(&reader), 0U);
}

TEST(AacDecoderExtPayloadParseTest, RejectsCountsWithoutExtensionType) {
  AAC_DECODER_INSTANCE decoder = {};
  std::array<UCHAR, 8> bytes = {};
  FDK_BITSTREAM reader = MakeReader(bytes, 0);
  int count = 3;

  const AAC_DECODER_ERROR result =
      CAacDecoder_ExtPayloadParse(&decoder, &reader, &count, ID_END, 0, 0);

  EXPECT_EQ(result, AAC_DEC_PARSE_ERROR);
  EXPECT_EQ(count, 3);
}

TEST(AacDecoderExtPayloadParseTest, RejectsCountsBeyondAvailableBits) {
  AAC_DECODER_INSTANCE decoder = {};
  std::array<UCHAR, 8> bytes = {0x10};
  FDK_BITSTREAM reader = MakeReader(bytes, 4);
  int count = 8;

  const AAC_DECODER_ERROR result =
      CAacDecoder_ExtPayloadParse(&decoder, &reader, &count, ID_END, 0, 0);

  EXPECT_EQ(result, AAC_DEC_DECODE_FRAME_ERROR);
  EXPECT_EQ(count, 8);
}

TEST(AacDecoderExtPayloadParseTest, AcceptsFillDataPattern) {
  AAC_DECODER_INSTANCE decoder = {};
  BitWriter bits;
  bits.Write(EXT_FILL_DATA, 4);
  bits.Write(0, 4);
  bits.Write(0xa5, 8);
  FDK_BITSTREAM reader = bits.Reader();
  int count = FDKgetValidBits(&reader);

  const AAC_DECODER_ERROR result =
      CAacDecoder_ExtPayloadParse(&decoder, &reader, &count, ID_END, 0, 0);

  EXPECT_EQ(result, AAC_DEC_OK);
  EXPECT_EQ(count, 0);
  EXPECT_EQ(FDKgetValidBits(&reader), 0U);
}

TEST(AacDecoderExtPayloadParseTest, RejectsInvalidFillDataPattern) {
  AAC_DECODER_INSTANCE decoder = {};
  BitWriter bits;
  bits.Write(EXT_FILL_DATA, 4);
  bits.Write(1, 4);
  bits.Write(0xa5, 8);
  FDK_BITSTREAM reader = bits.Reader();
  int count = FDKgetValidBits(&reader);

  const AAC_DECODER_ERROR result =
      CAacDecoder_ExtPayloadParse(&decoder, &reader, &count, ID_END, 0, 0);

  EXPECT_EQ(result, AAC_DEC_PARSE_ERROR);
  EXPECT_GT(count, 0);
}

TEST(AacDecoderExtPayloadParseTest, FillElementErrorSkipsRemainingPayload) {
  AAC_DECODER_INSTANCE decoder = {};
  BitWriter bits;
  bits.Write(EXT_FILL_DATA, 4);
  bits.Write(0, 4);
  bits.Write(0, 8);
  FDK_BITSTREAM reader = bits.Reader();
  int count = FDKgetValidBits(&reader);

  const AAC_DECODER_ERROR result =
      CAacDecoder_ExtPayloadParse(&decoder, &reader, &count, ID_END, 0, 1);

  EXPECT_EQ(result, AAC_DEC_OK);
  EXPECT_EQ(count, 0);
  EXPECT_EQ(FDKgetValidBits(&reader), 0U);
}

TEST(AacDecoderExtPayloadParseTest, CopiesDataElementAncillaryBytes) {
  AAC_DECODER_INSTANCE decoder = {};
  std::array<UCHAR, 4> out = {};
  ASSERT_EQ(CAacDecoder_AncDataInit(&decoder.ancData, out.data(), out.size()),
            AAC_DEC_OK);
  BitWriter bits;
  bits.Write(EXT_DATA_ELEMENT, 4);
  bits.Write(0, 4);
  bits.Write(2, 8);
  bits.Write(0x12, 8);
  bits.Write(0x34, 8);
  FDK_BITSTREAM reader = bits.Reader();
  int count = FDKgetValidBits(&reader);

  const AAC_DECODER_ERROR result =
      CAacDecoder_ExtPayloadParse(&decoder, &reader, &count, ID_END, 0, 0);

  EXPECT_EQ(result, AAC_DEC_OK);
  EXPECT_EQ(count, 0);
  EXPECT_EQ(decoder.ancData.nrElements, 1);
  EXPECT_EQ(decoder.ancData.offset[1], 2);
  EXPECT_EQ(out[0], 0x12);
  EXPECT_EQ(out[1], 0x34);
}

TEST(AacDecoderExtPayloadParseTest, RejectsUnsupportedDataElementVersion) {
  AAC_DECODER_INSTANCE decoder = {};
  BitWriter bits;
  bits.Write(EXT_DATA_ELEMENT, 4);
  bits.Write(1, 4);
  FDK_BITSTREAM reader = bits.Reader();
  int count = FDKgetValidBits(&reader);

  const AAC_DECODER_ERROR result =
      CAacDecoder_ExtPayloadParse(&decoder, &reader, &count, ID_END, 0, 0);

  EXPECT_EQ(result, AAC_DEC_PARSE_ERROR);
}

TEST(AacDecoderExtPayloadParseTest, RejectsNestedDataLengthPayload) {
  AAC_DECODER_INSTANCE decoder = {};
  decoder.flags[0] = AC_ER;
  BitWriter bits;
  bits.Write(EXT_DATA_LENGTH, 4);
  bits.Write(1, 4);
  bits.Write(EXT_DATA_LENGTH, 4);
  bits.Write(0, 4);
  FDK_BITSTREAM reader = bits.Reader();
  int count = FDKgetValidBits(&reader);

  const AAC_DECODER_ERROR result =
      CAacDecoder_ExtPayloadParse(&decoder, &reader, &count, ID_END, 0, 0);

  EXPECT_EQ(result, AAC_DEC_PARSE_ERROR);
}

TEST(AacDecoderExtPayloadParseTest, ParsesDataLengthWrappedFillPayload) {
  AAC_DECODER_INSTANCE decoder = {};
  decoder.flags[0] = AC_ER;
  BitWriter bits;
  bits.Write(EXT_DATA_LENGTH, 4);
  bits.Write(1, 4);
  bits.Write(EXT_FIL, 4);
  bits.Write(0, 4);
  FDK_BITSTREAM reader = bits.Reader();
  int count = FDKgetValidBits(&reader);

  const AAC_DECODER_ERROR result =
      CAacDecoder_ExtPayloadParse(&decoder, &reader, &count, ID_END, 0, 0);

  EXPECT_EQ(result, AAC_DEC_OK);
  EXPECT_EQ(count, 0);
  EXPECT_EQ(FDKgetValidBits(&reader), 0U);
}

TEST(AacDecoderExtPayloadParseTest, EldSbrPayloadFallsBackToFillSkip) {
  AAC_DECODER_INSTANCE decoder = {};
  decoder.flags[0] = AC_ELD;
  BitWriter bits;
  bits.Write(EXT_SBR_DATA, 4);
  bits.Write(0xab, 8);
  FDK_BITSTREAM reader = bits.Reader();
  int count = FDKgetValidBits(&reader);

  const AAC_DECODER_ERROR result =
      CAacDecoder_ExtPayloadParse(&decoder, &reader, &count, ID_END, 0, 0);

  EXPECT_EQ(result, AAC_DEC_OK);
  EXPECT_EQ(count, 0);
  EXPECT_EQ(FDKgetValidBits(&reader), 0U);
}

TEST(AacDecoderExtPayloadParseTest, RejectsSbrPayloadAfterNonChannelElement) {
  AAC_DECODER_INSTANCE decoder = {};
  BitWriter bits;
  bits.Write(EXT_SBR_DATA, 4);
  FDK_BITSTREAM reader = bits.Reader();
  int count = FDKgetValidBits(&reader);

  const AAC_DECODER_ERROR result =
      CAacDecoder_ExtPayloadParse(&decoder, &reader, &count, ID_END, 0, 0);

  EXPECT_EQ(result, AAC_DEC_PARSE_ERROR);
}

TEST(AacDecoderExtPayloadParseTest, RejectsMpsPayloadWhenPsIsPresent) {
  AAC_DECODER_INSTANCE decoder = {};
  decoder.flags[0] = AC_PS_PRESENT;
  BitWriter bits;
  bits.Write(EXT_SAC_DATA, 4);
  FDK_BITSTREAM reader = bits.Reader();
  int count = FDKgetValidBits(&reader);

  const AAC_DECODER_ERROR result =
      CAacDecoder_ExtPayloadParse(&decoder, &reader, &count, ID_END, 0, 0);

  EXPECT_EQ(result, AAC_DEC_PARSE_ERROR);
}

TEST(AacDecoderExtPayloadParseTest, SkipsDisabledMpsPayload) {
  AAC_DECODER_INSTANCE decoder = {};
  decoder.mpsEnableUser = 0;
  decoder.mpsEnableCurr = 0;
  decoder.streamInfo.aacSampleRate = 48000;
  decoder.streamInfo.aacSamplesPerFrame = 1024;
  BitWriter bits;
  bits.Write(EXT_SAC_DATA, 4);
  bits.Write(0xff, 8);
  FDK_BITSTREAM reader = bits.Reader();
  int count = FDKgetValidBits(&reader);

  const AAC_DECODER_ERROR result =
      CAacDecoder_ExtPayloadParse(&decoder, &reader, &count, ID_END, 0, 0);

  EXPECT_EQ(result, AAC_DEC_OK);
  EXPECT_EQ(count, 0);
  EXPECT_EQ(FDKgetValidBits(&reader), 0U);
}

TEST(AacDecoderElementTagsTest, FindsElementsInDecodedChannelOrder) {
  std::array<CAacDecoderChannelInfo, 5> channels = {};
  std::array<CAacDecoderChannelInfo *, 5> channelPtrs = {};
  std::array<MP4_ELEMENT_ID, 5> elements = {ID_SCE, ID_CPE, ID_SCE, ID_LFE,
                                            ID_END};
  for (size_t i = 0; i < channels.size(); ++i) {
    channelPtrs[i] = &channels[i];
  }
  channels[0].ElementInstanceTag = 1;
  channels[1].ElementInstanceTag = 2;
  channels[3].ElementInstanceTag = 3;
  channels[4].ElementInstanceTag = 4;

  EXPECT_EQ(findElementInstanceTag(2, ID_CPE, channelPtrs.data(), 5,
                                   elements.data(), elements.size()),
            1);
  EXPECT_EQ(findElementInstanceTag(4, ID_LFE, channelPtrs.data(), 5,
                                   elements.data(), elements.size()),
            1);
  EXPECT_EQ(findElementInstanceTag(9, ID_SCE, channelPtrs.data(), 5,
                                   elements.data(), elements.size()),
            0);
}

TEST(AacDecoderElementTagsTest, ValidatesAllPceChannelGroups) {
  std::array<CAacDecoderChannelInfo, 5> channels = {};
  std::array<CAacDecoderChannelInfo *, 5> channelPtrs = {};
  std::array<MP4_ELEMENT_ID, 5> elements = {ID_SCE, ID_CPE, ID_SCE, ID_LFE,
                                            ID_END};
  for (size_t i = 0; i < channels.size(); ++i) {
    channelPtrs[i] = &channels[i];
  }
  channels[0].ElementInstanceTag = 1;
  channels[1].ElementInstanceTag = 2;
  channels[3].ElementInstanceTag = 3;
  channels[4].ElementInstanceTag = 4;
  CProgramConfig pce = {};
  pce.NumChannels = 5;
  pce.NumFrontChannelElements = 1;
  pce.FrontElementTagSelect[0] = 1;
  pce.FrontElementIsCpe[0] = 0;
  pce.NumSideChannelElements = 1;
  pce.SideElementTagSelect[0] = 2;
  pce.SideElementIsCpe[0] = 1;
  pce.NumBackChannelElements = 1;
  pce.BackElementTagSelect[0] = 3;
  pce.BackElementIsCpe[0] = 0;
  pce.NumLfeChannelElements = 1;
  pce.LfeElementTagSelect[0] = 4;

  EXPECT_EQ(validateElementInstanceTags(&pce, channelPtrs.data(), 5,
                                        elements.data(), elements.size()),
            1);

  pce.BackElementTagSelect[0] = 9;
  EXPECT_EQ(validateElementInstanceTags(&pce, channelPtrs.data(), 5,
                                        elements.data(), elements.size()),
            0);
  pce.BackElementTagSelect[0] = 3;
  EXPECT_EQ(validateElementInstanceTags(&pce, channelPtrs.data(), 4,
                                        elements.data(), elements.size()),
            0);
}

TEST(AacDecoderStreamInfoTest, InitRestoresDocumentedDefaults) {
  CStreamInfo streamInfo = {};
  streamInfo.aacSampleRate = 48000;
  streamInfo.profile = 4;
  streamInfo.aot = AOT_AAC_LC;
  streamInfo.channelConfig = 2;
  streamInfo.epConfig = 1;
  streamInfo.numChannels = 2;
  streamInfo.drcProgRefLev = 10;
  streamInfo.drcPresMode = 1;
  streamInfo.outputLoudness = 7;

  CStreamInfoInit(&streamInfo);

  EXPECT_EQ(streamInfo.aacSampleRate, 0);
  EXPECT_EQ(streamInfo.profile, -1);
  EXPECT_EQ(streamInfo.aot, AOT_NONE);
  EXPECT_EQ(streamInfo.channelConfig, -1);
  EXPECT_EQ(streamInfo.epConfig, -1);
  EXPECT_EQ(streamInfo.numChannels, 0);
  EXPECT_EQ(streamInfo.drcProgRefLev, -1);
  EXPECT_EQ(streamInfo.drcPresMode, -1);
  EXPECT_EQ(streamInfo.outputLoudness, -1);
}

TEST(AacDecoderCrossFadeTest, PrepareCopiesInterleavedAndPlanarHistory) {
  std::array<PCM_DEC, TIME_DATA_FLUSH_SIZE * 2> samples = {};
  std::array<PCM_DEC, TIME_DATA_FLUSH_SIZE> left = {};
  std::array<PCM_DEC, TIME_DATA_FLUSH_SIZE> right = {};
  std::array<PCM_DEC *, 2> flush = {left.data(), right.data()};
  for (size_t i = 0; i < samples.size(); ++i) {
    samples[i] = static_cast<PCM_DEC>(i + 1);
  }

  EXPECT_EQ(CAacDecoder_PrepareCrossFade(samples.data(), flush.data(), 2,
                                         TIME_DATA_FLUSH_SIZE, 1),
            AAC_DEC_OK);

  EXPECT_EQ(left[0], 1);
  EXPECT_EQ(right[0], 2);
  EXPECT_EQ(left[1], 3);
  EXPECT_EQ(right[1], 4);

  left.fill(0);
  right.fill(0);
  EXPECT_EQ(CAacDecoder_PrepareCrossFade(samples.data(), flush.data(), 2,
                                         TIME_DATA_FLUSH_SIZE, 0),
            AAC_DEC_OK);

  EXPECT_EQ(left[0], 1);
  EXPECT_EQ(left[1], 2);
  EXPECT_EQ(right[0], TIME_DATA_FLUSH_SIZE + 1);
  EXPECT_EQ(right[1], TIME_DATA_FLUSH_SIZE + 2);
}

TEST(AacDecoderCrossFadeTest, ApplyBlendsFromFlushHistoryIntoCurrentSamples) {
  std::array<PCM_DEC, TIME_DATA_FLUSH_SIZE * 2> samples = {};
  std::array<PCM_DEC, TIME_DATA_FLUSH_SIZE> left = {};
  std::array<PCM_DEC, TIME_DATA_FLUSH_SIZE> right = {};
  std::array<PCM_DEC *, 2> flush = {left.data(), right.data()};
  samples.fill(1000);
  left.fill(100);
  right.fill(200);

  EXPECT_EQ(CAacDecoder_ApplyCrossFade(samples.data(), flush.data(), 2,
                                       TIME_DATA_FLUSH_SIZE, 1),
            AAC_DEC_OK);

  EXPECT_EQ(samples[0], 100);
  EXPECT_EQ(samples[1], 200);
  EXPECT_GT(samples[2], 100);
  EXPECT_GT(samples[3], 200);

  samples.fill(1000);
  EXPECT_EQ(CAacDecoder_ApplyCrossFade(samples.data(), flush.data(), 2,
                                       TIME_DATA_FLUSH_SIZE, 0),
            AAC_DEC_OK);

  EXPECT_EQ(samples[0], 100);
  EXPECT_EQ(samples[TIME_DATA_FLUSH_SIZE], 200);
}

TEST(AacDecoderAcceptFlagsTest, CopiesAllElementFlagsAndSelectedStreamFlags) {
  AAC_DECODER_INSTANCE decoder = {};
  std::array<UINT, kElementTableSize> elFlags = {};
  elFlags[0] = AC_EL_USAC_MPS212;
  elFlags[3] = AC_EL_USAC_NOISE;

  CAacDecoder_AcceptFlags(&decoder, nullptr, AC_USAC | AC_SBR_PRESENT,
                          elFlags.data(), 0, 0);

  EXPECT_EQ(decoder.flags[0], AC_USAC | AC_SBR_PRESENT);
  EXPECT_EQ(decoder.elFlags[0], AC_EL_USAC_MPS212);
  EXPECT_EQ(decoder.elFlags[3], AC_EL_USAC_NOISE);
}

TEST_F(CoreAacDecoderTest, OpenInitializesAncDataAndStreamInfoStorage) {
  ASSERT_NE(decoder_, nullptr);

  EXPECT_EQ(decoder_->ancData.buffer, nullptr);
  EXPECT_EQ(decoder_->ancData.bufferSize, 0);
  EXPECT_EQ(decoder_->ancData.nrElements, 0);
  EXPECT_EQ(decoder_->streamInfo.pChannelIndices, decoder_->channelIndices);
  EXPECT_EQ(decoder_->streamInfo.pChannelType, decoder_->channelType);
  EXPECT_EQ(decoder_->downscaleFactor, 1);
  EXPECT_EQ(decoder_->downscaleFactorInBS, 1);
}

TEST(AacDecoderGetStreamInfoTest, ReturnsNullForNullHandle) {
  EXPECT_EQ(CAacDecoder_GetStreamInfo(nullptr), nullptr);
}

TEST_F(CoreAacDecoderTest, CtrlCfgChangeStoresFlushAndBuildUpState) {
  ASSERT_NE(decoder_, nullptr);

  const AAC_DECODER_ERROR result =
      CAacDecoder_CtrlCFGChange(decoder_, 3, -2, 4, -1);

  EXPECT_EQ(result, AAC_DEC_OK);
  EXPECT_EQ(decoder_->flushStatus, 3);
  EXPECT_EQ(decoder_->flushCnt, -2);
  EXPECT_EQ(decoder_->buildUpStatus, 4);
  EXPECT_EQ(decoder_->buildUpCnt, -1);
}

TEST_F(CoreAacDecoderTest, InitRejectsUnsupportedAot) {
  ASSERT_NE(decoder_, nullptr);
  CSAudioSpecificConfig asc = {};
  UCHAR configChanged = 0;
  asc.m_aot = AOT_NULL_OBJECT;

  const AAC_DECODER_ERROR result =
      CAacDecoder_Init(decoder_, &asc, 0, &configChanged);

  EXPECT_EQ(result, AAC_DEC_UNSUPPORTED_AOT);
}

TEST_F(CoreAacDecoderTest, InitRejectsScalableExtensionLayering) {
  ASSERT_NE(decoder_, nullptr);
  CSAudioSpecificConfig asc = {};
  UCHAR configChanged = 0;
  asc.m_aot = AOT_ER_AAC_SCAL;
  asc.m_sc.m_gaSpecificConfig.m_layer = 1;

  const AAC_DECODER_ERROR result =
      CAacDecoder_Init(decoder_, &asc, 0, &configChanged);

  EXPECT_EQ(result, AAC_DEC_UNSUPPORTED_FORMAT);
}

TEST(AacDecoderCloseTest, AcceptsNullHandle) {
  EXPECT_NO_FATAL_FAILURE(CAacDecoder_Close(nullptr));
}

TEST_F(CoreAacDecoderTest, SignalInterruptionHandlesUsacWithoutChannels) {
  ASSERT_NE(decoder_, nullptr);
  decoder_->flags[0] = AC_USAC;
  decoder_->aacChannels = 0;

  EXPECT_NO_FATAL_FAILURE(CAacDecoder_SignalInterruption(decoder_));
}

TEST_F(PublicAacDecoderTest, OpenCapsLayerCountToSingleLayer) {
  ASSERT_NE(decoder_, nullptr);

  EXPECT_EQ(decoder_->nrOfLayers, 1);
}

TEST_F(PublicAacDecoderTest, GetStreamInfoReturnsDecoderStorage) {
  ASSERT_NE(decoder_, nullptr);

  EXPECT_EQ(aacDecoder_GetStreamInfo(decoder_), &decoder_->streamInfo);
}

TEST_F(PublicAacDecoderTest, SyncQmfModeUsesHqForUsacStreams) {
  ASSERT_NE(decoder_, nullptr);
  decoder_->qmfModeUser = NOT_DEFINED;
  decoder_->streamInfo.aot = AOT_USAC;
  decoder_->streamInfo.aacNumChannels = 2;
  decoder_->flags[0] = 0;
  decoder_->mpsEnableCurr = 0;

  CAacDecoder_SyncQmfMode(decoder_);

  EXPECT_EQ(decoder_->qmfModeCurr, MODE_HQ);
  EXPECT_FALSE(decoder_->psPossible);
}

TEST_F(PublicAacDecoderTest, SyncQmfModeUsesLpWhenNoSpecialModeIsNeeded) {
  ASSERT_NE(decoder_, nullptr);
  decoder_->qmfModeUser = NOT_DEFINED;
  decoder_->streamInfo.aot = AOT_AAC_LC;
  decoder_->streamInfo.aacNumChannels = 2;
  decoder_->flags[0] = 0;
  decoder_->mpsEnableCurr = 0;

  CAacDecoder_SyncQmfMode(decoder_);

  EXPECT_EQ(decoder_->qmfModeCurr, MODE_LP);
  EXPECT_FALSE(decoder_->psPossible);
}

TEST_F(PublicAacDecoderTest, SyncQmfModeKeepsPsPossibleForSingleChannelPsStream) {
  ASSERT_NE(decoder_, nullptr);
  decoder_->qmfModeUser = NOT_DEFINED;
  decoder_->streamInfo.aot = AOT_PS;
  decoder_->streamInfo.aacNumChannels = 1;
  decoder_->flags[0] = 0;
  decoder_->mpsEnableCurr = 0;

  CAacDecoder_SyncQmfMode(decoder_);

  EXPECT_EQ(decoder_->qmfModeCurr, MODE_HQ);
  EXPECT_TRUE(decoder_->psPossible);
}

TEST_F(PublicAacDecoderTest, SyncQmfModeOverridesLowDelayMpsLowPowerRequest) {
  ASSERT_NE(decoder_, nullptr);
  decoder_->qmfModeUser = MODE_LP;
  decoder_->streamInfo.aot = AOT_ER_AAC_LD;
  decoder_->streamInfo.aacNumChannels = 2;
  decoder_->flags[0] = AC_MPS_PRESENT;
  decoder_->mpsEnableCurr = 1;

  CAacDecoder_SyncQmfMode(decoder_);

  EXPECT_EQ(decoder_->qmfModeCurr, MODE_HQ);
}

}  // namespace
