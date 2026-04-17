#include <array>
#include <initializer_list>

#include <gtest/gtest.h>

#define CProgramConfig_Reset CProgramConfig_Reset_for_test
#define CProgramConfig_Init CProgramConfig_Init_for_test
#define CProgramConfig_IsValid CProgramConfig_IsValid_for_test
#define CProgramConfig_Read CProgramConfig_Read_for_test
#define CProgramConfig_ReadHeightExt CProgramConfig_ReadHeightExt_for_test
#define CProgramConfig_Compare CProgramConfig_Compare_for_test
#define CProgramConfig_GetDefault CProgramConfig_GetDefault_for_test
#define CProgramConfig_LookupElement CProgramConfig_LookupElement_for_test
#define CProgramConfig_GetChannelDescription CProgramConfig_GetChannelDescription_for_test
#define CProgramConfig_GetPceChMap CProgramConfig_GetPceChMap_for_test
#define CProgramConfig_GetElementTable CProgramConfig_GetElementTable_for_test
#define AudioSpecificConfig_Init AudioSpecificConfig_Init_for_test
#define AudioSpecificConfig_Parse AudioSpecificConfig_Parse_for_test
#define AudioSpecificConfig_ExtensionParse AudioSpecificConfig_ExtensionParse_for_test
#define Drm_xHEAACStaticConfig Drm_xHEAACStaticConfig_for_test
#define DrmRawSdcAudioConfig_Parse DrmRawSdcAudioConfig_Parse_for_test
#define StoreConfigAsBitstream StoreConfigAsBitstream_for_test
#define UsacConfig_SetCoreSbrFrameLengthIndex UsacConfig_SetCoreSbrFrameLengthIndex_for_test
#include "../../libMpegTPDec/src/tpdec_asc.cpp"
#undef UsacConfig_SetCoreSbrFrameLengthIndex
#undef StoreConfigAsBitstream
#undef CProgramConfig_Reset
#undef CProgramConfig_Init
#undef CProgramConfig_IsValid
#undef CProgramConfig_Read
#undef CProgramConfig_ReadHeightExt
#undef CProgramConfig_Compare
#undef CProgramConfig_GetDefault
#undef CProgramConfig_LookupElement
#undef CProgramConfig_GetChannelDescription
#undef CProgramConfig_GetPceChMap
#undef CProgramConfig_GetElementTable
#undef AudioSpecificConfig_Init
#undef AudioSpecificConfig_Parse
#undef AudioSpecificConfig_ExtensionParse
#undef Drm_xHEAACStaticConfig
#undef DrmRawSdcAudioConfig_Parse

namespace {

struct BitBuffer {
  std::array<UCHAR, 128> buffer = {};
  FDK_BITSTREAM writer = {};

  BitBuffer() {
    FDKinitBitStream(&writer, buffer.data(), buffer.size(), 0, BS_WRITER);
  }

  void Write(UINT value, UINT bits) { FDKwriteBits(&writer, value, bits); }

  UINT Sync() {
    FDKsyncCache(&writer);
    return FDKgetValidBits(&writer);
  }

  FDK_BITSTREAM MakeReader() {
    FDK_BITSTREAM reader = {};
    FDKinitBitStream(&reader, buffer.data(), buffer.size(), Sync(), BS_READER);
    return reader;
  }
};

BitBuffer BuildHeightExtension(std::initializer_list<UINT> frontValues,
                               std::initializer_list<UINT> sideValues,
                               std::initializer_list<UINT> backValues,
                               bool corruptCrc = false) {
  BitBuffer bits;
  FDK_CRCINFO crcInfo = {};
  FDKcrcInit(&crcInfo, 0x07, 0xFF, 8);
  const INT crcRegion = FDKcrcStartReg(&crcInfo, &bits.writer, 0);

  bits.Write(PCE_HEIGHT_EXT_SYNC, 8);
  for (UINT value : frontValues) {
    bits.Write(value, 2);
  }
  for (UINT value : sideValues) {
    bits.Write(value, 2);
  }
  for (UINT value : backValues) {
    bits.Write(value, 2);
  }
  FDKbyteAlign(&bits.writer, 0);
  FDKcrcEndReg(&crcInfo, &bits.writer, crcRegion);

  UCHAR crcValue = FDKcrcGetCRC(&crcInfo);
  if (corruptCrc) {
    crcValue ^= 0xFF;
  }
  bits.Write(crcValue, 8);
  bits.Sync();
  return bits;
}

TEST(CProgramConfigLifecycleTest, InitResetAndValidityExposeStoredState) {
  CProgramConfig pce = {};
  pce.elCounter = 7;
  pce.isValid = 1;

  CProgramConfig_Reset_for_test(&pce);
  EXPECT_EQ(pce.elCounter, 0);

  CProgramConfig_Init_for_test(&pce);
  EXPECT_EQ(pce.SamplingFrequencyIndex, 0xf);
  EXPECT_EQ(CProgramConfig_IsValid_for_test(&pce), 0);

  pce.isValid = 1;
  EXPECT_EQ(CProgramConfig_IsValid_for_test(&pce), 1);
}

TEST(CProgramConfigCheckTest, AcceptsDefaultOrderingAndRejectsInvalidFrontSideAndBackSequences) {
  CProgramConfig valid = {};
  CProgramConfig_GetDefault_for_test(&valid, 6);
  EXPECT_EQ(CProgramConfig_Check(&valid), 0);

  CProgramConfig invalid_front = {};
  invalid_front.NumFrontChannelElements = 2;
  invalid_front.FrontElementIsCpe[0] = 1;
  invalid_front.FrontElementIsCpe[1] = 0;
  EXPECT_EQ(CProgramConfig_Check(&invalid_front), 1);

  CProgramConfig invalid_side = {};
  invalid_side.NumSideChannelElements = 1;
  invalid_side.SideElementIsCpe[0] = 0;
  EXPECT_EQ(CProgramConfig_Check(&invalid_side), 1);

  CProgramConfig invalid_back = {};
  invalid_back.NumBackChannelElements = 2;
  invalid_back.BackElementIsCpe[0] = 0;
  invalid_back.BackElementIsCpe[1] = 1;
  EXPECT_EQ(CProgramConfig_Check(&invalid_back), 1);
}

TEST(CProgramConfigCompareTest, DistinguishesEqualSameChannelsAndDifferentLayouts) {
  CProgramConfig base = {};
  CProgramConfig_GetDefault_for_test(&base, 2);

  CProgramConfig equal = base;
  EXPECT_EQ(CProgramConfig_Compare_for_test(&base, &equal), 0);

  CProgramConfig same_channels = base;
  same_channels.FrontElementTagSelect[0] = 3;
  EXPECT_EQ(CProgramConfig_Compare_for_test(&base, &same_channels), 1);

  CProgramConfig different_layout = base;
  different_layout.NumChannels = 3;
  EXPECT_EQ(CProgramConfig_Compare_for_test(&base, &different_layout), -1);

  CProgramConfig different_height = {};
  CProgramConfig_GetDefault_for_test(&different_height, 14);
  CProgramConfig another_height = different_height;
  another_height.FrontElementHeightInfo[2] = 0;
  EXPECT_EQ(CProgramConfig_Compare_for_test(&different_height, &another_height),
            2);
}

TEST(CProgramConfigDefaultsTest, BuildsKnownLayoutsAndSequentialTags) {
  CProgramConfig stereo = {};
  CProgramConfig_GetDefault_for_test(&stereo, 2);
  EXPECT_EQ(stereo.isValid, 1);
  EXPECT_EQ(stereo.NumFrontChannelElements, 1);
  EXPECT_EQ(stereo.FrontElementIsCpe[0], 1);
  EXPECT_EQ(stereo.NumChannels, 2);
  EXPECT_EQ(stereo.FrontElementTagSelect[0], 0);

  CProgramConfig front_top = {};
  CProgramConfig_GetDefault_for_test(&front_top, 14);
  EXPECT_EQ(front_top.isValid, 1);
  EXPECT_EQ(front_top.NumChannels, 8);
  EXPECT_EQ(front_top.FrontElementHeightInfo[2], 1);
  EXPECT_EQ(front_top.NumLfeChannelElements, 1);

  CProgramConfig explicit_invalid = {};
  CProgramConfig_GetDefault_for_test(&explicit_invalid, 0);
  EXPECT_EQ(explicit_invalid.isValid, 0);

  CProgramConfig special = {};
  CProgramConfig_GetDefault_for_test(&special, 32);
  EXPECT_EQ(special.isValid, 1);
  EXPECT_EQ(special.NumSideChannelElements, 1);
  EXPECT_EQ(special.NumBackChannelElements, 1);
  EXPECT_EQ(special.NumLfeChannelElements, 1);
  EXPECT_EQ(special.NumChannels, 8);
  EXPECT_EQ(special.NumEffectiveChannels, 7);
}

TEST(CProgramConfigImplicitChannelTypeTest, MapsBackLfeAndTopFrontChannelsForKnownLayouts) {
  AUDIO_CHANNEL_TYPE ch_type = ACT_NONE;
  UCHAR ch_index = 0xff;

  getImplicitAudioChannelTypeAndIndex(&ch_type, &ch_index, 5, 3);
  EXPECT_EQ(ch_type, ACT_BACK);
  EXPECT_EQ(ch_index, 0);

  getImplicitAudioChannelTypeAndIndex(&ch_type, &ch_index, 14, 6);
  EXPECT_EQ(ch_type, ACT_FRONT_TOP);
  EXPECT_EQ(ch_index, 0);

  getImplicitAudioChannelTypeAndIndex(&ch_type, &ch_index, 14, 7);
  EXPECT_EQ(ch_type, ACT_FRONT_TOP);
  EXPECT_EQ(ch_index, 1);

  getImplicitAudioChannelTypeAndIndex(&ch_type, &ch_index, 8, 3);
  EXPECT_EQ(ch_type, ACT_NONE);
}

TEST(CProgramConfigLookupElementTest, SupportsImplicitLookupFallbacksAndExplicitPceLookup) {
  CProgramConfig implicit_pce = {};
  std::array<UCHAR, 8> ch_mapping = {};
  std::array<AUDIO_CHANNEL_TYPE, 8> ch_type = {};
  std::array<UCHAR, 8> ch_index = {};
  std::array<MP4_ELEMENT_ID, 8> el_list = {ID_CPE, ID_NONE};
  UCHAR el_mapping = 0xff;

  EXPECT_EQ(CProgramConfig_LookupElement_for_test(
                &implicit_pce, 2, 0, 0, ch_mapping.data(), ch_type.data(),
                ch_index.data(), ch_type.size(), &el_mapping, el_list.data(),
                ID_CPE),
            1);
  EXPECT_EQ(el_mapping, 0);
  EXPECT_EQ(ch_type[0], ACT_FRONT);
  EXPECT_EQ(ch_index[0], 0);
  EXPECT_EQ(ch_type[1], ACT_FRONT);
  EXPECT_EQ(ch_index[1], 1);

  implicit_pce.elCounter = 0;
  EXPECT_EQ(CProgramConfig_LookupElement_for_test(
                &implicit_pce, 2, 0, 0, ch_mapping.data(), ch_type.data(),
                ch_index.data(), ch_type.size(), &el_mapping, el_list.data(),
                ID_SCE),
            1);
  EXPECT_EQ(ch_type[0], ACT_FRONT);
  EXPECT_EQ(ch_index[0], 0);

  implicit_pce.elCounter = 0;
  EXPECT_EQ(CProgramConfig_LookupElement_for_test(
                &implicit_pce, 1, 0, 0, ch_mapping.data(), ch_type.data(),
                ch_index.data(), ch_type.size(), &el_mapping, el_list.data(),
                ID_LFE),
            0);

  CProgramConfig explicit_pce = {};
  CProgramConfig_GetDefault_for_test(&explicit_pce, 6);
  explicit_pce.elCounter = 0;
  EXPECT_EQ(CProgramConfig_LookupElement_for_test(
                &explicit_pce, 0, explicit_pce.FrontElementTagSelect[0], 0,
                ch_mapping.data(), ch_type.data(), ch_index.data(),
                ch_type.size(), &el_mapping, el_list.data(), ID_SCE),
            1);
  EXPECT_EQ(el_mapping, 0);
  EXPECT_EQ(ch_type[0], ACT_FRONT);

  EXPECT_EQ(CProgramConfig_LookupElement_for_test(
                &explicit_pce, 0, 99, 0, ch_mapping.data(), ch_type.data(),
                ch_index.data(), ch_type.size(), &el_mapping, el_list.data(),
                ID_CCE),
            0);
}

TEST(CProgramConfigChannelDescriptionTest, DescribesExplicitAndImplicitLayouts) {
  CProgramConfig explicit_pce = {};
  CProgramConfig_GetDefault_for_test(&explicit_pce, 14);
  std::array<AUDIO_CHANNEL_TYPE, 8> explicit_types = {};
  std::array<UCHAR, 8> explicit_indices = {};

  CProgramConfig_GetChannelDescription_for_test(0, &explicit_pce,
                                                explicit_types.data(),
                                                explicit_indices.data());
  EXPECT_EQ(explicit_types[0], ACT_FRONT);
  EXPECT_EQ(explicit_types[1], ACT_FRONT);
  EXPECT_EQ(explicit_types[5], ACT_LFE);
  EXPECT_EQ(explicit_types[6], ACT_FRONT_TOP);
  EXPECT_EQ(explicit_types[7], ACT_FRONT_TOP);

  std::array<AUDIO_CHANNEL_TYPE, 8> implicit_types = {};
  std::array<UCHAR, 8> implicit_indices = {};
  CProgramConfig_GetChannelDescription_for_test(6, nullptr, implicit_types.data(),
                                                implicit_indices.data());
  EXPECT_EQ(implicit_types[0], ACT_FRONT);
  EXPECT_EQ(implicit_types[3], ACT_BACK);
  EXPECT_EQ(implicit_types[5], ACT_LFE);
}

TEST(CProgramConfigHeightExtTest,
     ParsesValidExtensionAndHandlesInvalidHeightCrcAndMissingSync) {
  {
    CProgramConfig pce = {};
    pce.NumFrontChannelElements = 2;
    pce.NumSideChannelElements = 1;
    pce.NumBackChannelElements = 1;

    BitBuffer bits = BuildHeightExtension({0, 1}, {2}, {1});
    FDK_BITSTREAM reader = bits.MakeReader();
    int bytesAvailable = 4;

    EXPECT_EQ(CProgramConfig_ReadHeightExt_for_test(&pce, &reader,
                                                    &bytesAvailable, 0),
              0);
    EXPECT_EQ(bytesAvailable, 1);
    EXPECT_EQ(pce.FrontElementHeightInfo[0], 0);
    EXPECT_EQ(pce.FrontElementHeightInfo[1], 1);
    EXPECT_EQ(pce.SideElementHeightInfo[0], 2);
    EXPECT_EQ(pce.BackElementHeightInfo[0], 1);
  }

  {
    CProgramConfig pce = {};
    pce.NumFrontChannelElements = 1;

    BitBuffer bits = BuildHeightExtension({3}, {}, {});
    FDK_BITSTREAM reader = bits.MakeReader();
    int bytesAvailable = 3;

    EXPECT_EQ(CProgramConfig_ReadHeightExt_for_test(&pce, &reader,
                                                    &bytesAvailable, 0),
              -2);
    EXPECT_EQ(bytesAvailable, 0);
    EXPECT_EQ(pce.FrontElementHeightInfo[0], 0);
  }

  {
    CProgramConfig pce = {};
    pce.NumFrontChannelElements = 1;

    BitBuffer bits = BuildHeightExtension({1}, {}, {}, true);
    FDK_BITSTREAM reader = bits.MakeReader();
    int bytesAvailable = 3;

    EXPECT_EQ(CProgramConfig_ReadHeightExt_for_test(&pce, &reader,
                                                    &bytesAvailable, 0),
              -1);
    EXPECT_EQ(bytesAvailable, 0);
    EXPECT_EQ(pce.FrontElementHeightInfo[0], 0);
  }

  {
    CProgramConfig pce = {};
    pce.FrontElementHeightInfo[0] = 2;

    BitBuffer bits;
    bits.Write(0x00, 8);
    bits.Write(0x55, 8);
    bits.Write(0xAA, 8);
    FDK_BITSTREAM reader = bits.MakeReader();
    const UINT validBitsBefore = FDKgetValidBits(&reader);
    int bytesAvailable = 3;

    EXPECT_EQ(CProgramConfig_ReadHeightExt_for_test(&pce, &reader,
                                                    &bytesAvailable, 0),
              0);
    EXPECT_EQ(bytesAvailable, 3);
    EXPECT_EQ(FDKgetValidBits(&reader), validBitsBefore);
    EXPECT_EQ(pce.FrontElementHeightInfo[0], 2);
  }
}

TEST(CProgramConfigMappingTest, ProducesCanonicalMapsAndRecognizesImplicitLayouts) {
  CProgramConfig frontHeight = {};
  CProgramConfig_GetDefault_for_test(&frontHeight, 14);

  std::array<UCHAR, 8> pceChMap = {};
  EXPECT_EQ(CProgramConfig_GetPceChMap_for_test(&frontHeight, pceChMap.data(),
                                                pceChMap.size()),
            0);
  EXPECT_EQ(pceChMap[0], 0);
  EXPECT_EQ(pceChMap[1], 1);
  EXPECT_EQ(pceChMap[2], 2);
  EXPECT_EQ(pceChMap[3], 5);
  EXPECT_EQ(pceChMap[4], 6);
  EXPECT_EQ(pceChMap[5], 7);
  EXPECT_EQ(pceChMap[6], 3);
  EXPECT_EQ(pceChMap[7], 4);

  std::array<UCHAR, 7> shortMap = {};
  EXPECT_EQ(CProgramConfig_GetPceChMap_for_test(&frontHeight, shortMap.data(),
                                                shortMap.size()),
            -1);

  {
    CProgramConfig config = {};
    CProgramConfig_GetDefault_for_test(&config, 6);
    std::array<MP4_ELEMENT_ID, 8> elementTable = {};
    UCHAR chMapIdx = 0;

    EXPECT_EQ(CProgramConfig_GetElementTable_for_test(
                  &config, elementTable.data(), elementTable.size(), &chMapIdx),
              4);
    EXPECT_EQ(chMapIdx, 6);
    EXPECT_EQ(elementTable[0], ID_SCE);
    EXPECT_EQ(elementTable[1], ID_CPE);
    EXPECT_EQ(elementTable[2], ID_CPE);
    EXPECT_EQ(elementTable[3], ID_LFE);
  }

  {
    CProgramConfig config = {};
    CProgramConfig_GetDefault_for_test(&config, 11);
    std::array<MP4_ELEMENT_ID, 8> elementTable = {};
    UCHAR chMapIdx = 0;

    EXPECT_EQ(CProgramConfig_GetElementTable_for_test(
                  &config, elementTable.data(), elementTable.size(), &chMapIdx),
              5);
    EXPECT_EQ(chMapIdx, 11);
  }

  {
    CProgramConfig config = {};
    CProgramConfig_GetDefault_for_test(&config, 32);
    std::array<MP4_ELEMENT_ID, 8> elementTable = {};
    UCHAR chMapIdx = 0;

    EXPECT_EQ(CProgramConfig_GetElementTable_for_test(
                  &config, elementTable.data(), elementTable.size(), &chMapIdx),
              5);
    EXPECT_EQ(chMapIdx, 12);
  }

  {
    CProgramConfig config = {};
    CProgramConfig_GetDefault_for_test(&config, 6);
    std::array<MP4_ELEMENT_ID, 3> elementTable = {};
    UCHAR chMapIdx = 77;

    EXPECT_EQ(CProgramConfig_GetElementTable_for_test(
                  &config, elementTable.data(), elementTable.size(), &chMapIdx),
              0);
    EXPECT_EQ(chMapIdx, 0);
  }
}

TEST(CProgramConfigImplicitChannelTypeTest, HandlesSevenElevenAndTwelveLayouts) {
  AUDIO_CHANNEL_TYPE chType = ACT_NONE;
  UCHAR chIndex = 0xFF;

  getImplicitAudioChannelTypeAndIndex(&chType, &chIndex, 7, 3);
  EXPECT_EQ(chType, ACT_FRONT);
  EXPECT_EQ(chIndex, 3);

  getImplicitAudioChannelTypeAndIndex(&chType, &chIndex, 7, 6);
  EXPECT_EQ(chType, ACT_BACK);
  EXPECT_EQ(chIndex, 1);

  getImplicitAudioChannelTypeAndIndex(&chType, &chIndex, 11, 6);
  EXPECT_EQ(chType, ACT_LFE);
  EXPECT_EQ(chIndex, 0);

  getImplicitAudioChannelTypeAndIndex(&chType, &chIndex, 12, 5);
  EXPECT_EQ(chType, ACT_BACK);
  EXPECT_EQ(chIndex, 2);

  getImplicitAudioChannelTypeAndIndex(&chType, &chIndex, 12, 7);
  EXPECT_EQ(chType, ACT_LFE);
  EXPECT_EQ(chIndex, 0);
}

TEST(TpdecAscBitstreamHelperTest, ReadsEscapedAotAndSampleRateForms) {
  {
    BitBuffer bits;
    bits.Write(2, 5);
    FDK_BITSTREAM reader = bits.MakeReader();
    EXPECT_EQ(getAOT(&reader), AOT_AAC_LC);
  }

  {
    BitBuffer bits;
    bits.Write(AOT_ESCAPE, 5);
    bits.Write(5, 6);
    FDK_BITSTREAM reader = bits.MakeReader();
    EXPECT_EQ(getAOT(&reader), static_cast<AUDIO_OBJECT_TYPE>(37));
  }

  {
    BitBuffer bits;
    bits.Write(4, 4);
    FDK_BITSTREAM reader = bits.MakeReader();
    UCHAR index = 0xFF;
    EXPECT_EQ(getSampleRate(&reader, &index, 4), 44100);
    EXPECT_EQ(index, 4);
  }

  {
    BitBuffer bits;
    bits.Write(0xF, 4);
    bits.Write(48000, 24);
    FDK_BITSTREAM reader = bits.MakeReader();
    UCHAR index = 0;
    EXPECT_EQ(getSampleRate(&reader, &index, 4), 48000);
    EXPECT_EQ(index, 0xF);
  }

  {
    BitBuffer bits;
    bits.Write(0xF, 4);
    bits.Write(0x12, 8);
    FDK_BITSTREAM reader = bits.MakeReader();
    UCHAR index = 9;
    EXPECT_EQ(getSampleRate(&reader, &index, 4), 0);
    EXPECT_EQ(index, 9);
  }
}

TEST(TpdecAscBitstreamHelperTest, SkipsUsacAndNonUsacSbrHeaders) {
  {
    BitBuffer bits;
    bits.Write(0, 6);
    bits.Write(0, 8);
    bits.Write(1, 1);
    bits.Write(1, 1);
    bits.Write(0, 11);
    FDK_BITSTREAM reader = bits.MakeReader();
    const UINT bitsBefore = FDKgetValidBits(&reader);

    EXPECT_EQ(skipSbrHeader(&reader, 0), 27);
    EXPECT_EQ(FDKgetValidBits(&reader), bitsBefore - 27);
  }

  {
    BitBuffer bits;
    bits.Write(0, 8);
    bits.Write(1, 1);
    bits.Write(0, 1);
    bits.Write(0, 5);
    FDK_BITSTREAM reader = bits.MakeReader();
    const UINT bitsBefore = FDKgetValidBits(&reader);

    EXPECT_EQ(skipSbrHeader(&reader, 1), 15);
    EXPECT_EQ(FDKgetValidBits(&reader), bitsBefore - 15);
  }
}

TEST(TpdecAscUsacConfigTest, MapsFrameLengthIndexToCoreAndSbrRatios) {
  {
    CSAudioSpecificConfig asc = {};
    asc.m_samplingFrequency = 48000;
    asc.m_samplingFrequencyIndex = getSamplingRateIndex(48000, 4);

    EXPECT_EQ(UsacConfig_SetCoreSbrFrameLengthIndex_for_test(&asc, 1),
              TRANSPORTDEC_OK);
    EXPECT_EQ(asc.m_samplesPerFrame, 1024);
    EXPECT_EQ(asc.m_sbrPresentFlag, 0);
  }

  {
    CSAudioSpecificConfig asc = {};
    asc.m_samplingFrequency = 48000;
    asc.m_samplingFrequencyIndex = getSamplingRateIndex(48000, 4);

    EXPECT_EQ(UsacConfig_SetCoreSbrFrameLengthIndex_for_test(&asc, 2),
              TRANSPORTDEC_OK);
    EXPECT_EQ(asc.m_extensionSamplingFrequency, 48000U);
    EXPECT_EQ(asc.m_samplingFrequency, 18000U);
    EXPECT_EQ(asc.m_samplesPerFrame, 768);
    EXPECT_EQ(asc.m_sc.m_usacConfig.m_sbrRatioIndex, 2);
    EXPECT_EQ(asc.m_sbrPresentFlag, 1);
  }

  {
    CSAudioSpecificConfig asc = {};
    asc.m_samplingFrequency = 48000;
    asc.m_samplingFrequencyIndex = getSamplingRateIndex(48000, 4);

    EXPECT_EQ(UsacConfig_SetCoreSbrFrameLengthIndex_for_test(&asc, 3),
              TRANSPORTDEC_OK);
    EXPECT_EQ(asc.m_samplingFrequency, 24000U);
    EXPECT_EQ(asc.m_samplesPerFrame, 1024);
    EXPECT_EQ(asc.m_sc.m_usacConfig.m_sbrRatioIndex, 3);
  }

  {
    CSAudioSpecificConfig asc = {};
    asc.m_samplingFrequency = 48000;
    asc.m_samplingFrequencyIndex = getSamplingRateIndex(48000, 4);

    EXPECT_EQ(UsacConfig_SetCoreSbrFrameLengthIndex_for_test(&asc, 4),
              TRANSPORTDEC_OK);
    EXPECT_EQ(asc.m_samplingFrequency, 12000U);
    EXPECT_EQ(asc.m_samplesPerFrame, 1024);
    EXPECT_EQ(asc.m_sc.m_usacConfig.m_sbrRatioIndex, 1);
  }

  {
    CSAudioSpecificConfig asc = {};
    EXPECT_EQ(UsacConfig_SetCoreSbrFrameLengthIndex_for_test(&asc, 5),
              TRANSPORTDEC_PARSE_ERROR);
  }
}

TEST(TpdecAscStoreConfigTest, CopiesForwardAndBackwardConfigWindowsAndRejectsOverflow) {
  BitBuffer bits;
  bits.Write(0xAB, 8);
  bits.Write(0xCD, 8);
  bits.Write(0xEF, 8);

  {
    FDK_BITSTREAM reader = bits.MakeReader();
    std::array<UCHAR, 4> config = {};
    const UINT bitsBefore = FDKgetValidBits(&reader);

    EXPECT_EQ(StoreConfigAsBitstream_for_test(&reader, 12, config.data(),
                                              config.size()),
              0U);
    EXPECT_EQ(config[0], 0xAB);
    EXPECT_EQ(config[1], 0xC0);
    EXPECT_EQ(FDKgetValidBits(&reader), bitsBefore);
  }

  {
    FDK_BITSTREAM reader = bits.MakeReader();
    FDKpushFor(&reader, 12);
    std::array<UCHAR, 4> config = {};
    const UINT bitsBefore = FDKgetValidBits(&reader);

    EXPECT_EQ(StoreConfigAsBitstream_for_test(&reader, -12, config.data(),
                                              config.size()),
              0U);
    EXPECT_EQ(config[0], 0xAB);
    EXPECT_EQ(config[1], 0xC0);
    EXPECT_EQ(FDKgetValidBits(&reader), bitsBefore);
  }

  {
    FDK_BITSTREAM reader = bits.MakeReader();
    std::array<UCHAR, 1> config = {};

    EXPECT_EQ(StoreConfigAsBitstream_for_test(&reader, 12, config.data(),
                                              config.size()),
              1U);
  }
}

TEST(TpdecAscExtensionParseTest, ParsesSbrPsAndBsacExtensionsAndRejectsUsacMismatch) {
  {
    CSAudioSpecificConfig asc = {};
    BitBuffer bits;
    bits.Write(ASCEXT_SBR, 11);
    bits.Write(AOT_SBR, 5);
    bits.Write(1, 1);
    bits.Write(4, 4);
    bits.Write(ASCEXT_PS, 11);
    bits.Write(1, 1);
    FDK_BITSTREAM reader = bits.MakeReader();
    CSTpCallBacks callbacks = {};

    EXPECT_EQ(AudioSpecificConfig_ExtensionParse_for_test(&asc, &reader,
                                                          &callbacks),
              TRANSPORTDEC_OK);
    EXPECT_EQ(asc.m_extensionAudioObjectType, AOT_SBR);
    EXPECT_EQ(asc.m_sbrPresentFlag, 1);
    EXPECT_EQ(asc.m_extensionSamplingFrequency, 44100U);
    EXPECT_EQ(asc.m_psPresentFlag, 1);
  }

  {
    CSAudioSpecificConfig asc = {};
    BitBuffer bits;
    bits.Write(ASCEXT_SBR, 11);
    bits.Write(AOT_ER_BSAC, 5);
    bits.Write(1, 1);
    bits.Write(4, 4);
    bits.Write(2, 4);
    FDK_BITSTREAM reader = bits.MakeReader();
    CSTpCallBacks callbacks = {};

    EXPECT_EQ(AudioSpecificConfig_ExtensionParse_for_test(&asc, &reader,
                                                          &callbacks),
              TRANSPORTDEC_OK);
    EXPECT_EQ(asc.m_extensionAudioObjectType, AOT_ER_BSAC);
    EXPECT_EQ(asc.m_extensionChannelConfiguration, 2);
  }

  {
    CSAudioSpecificConfig asc = {};
    asc.m_aot = AOT_USAC;
    asc.m_sc.m_usacConfig.m_sbrRatioIndex = 0;
    BitBuffer bits;
    bits.Write(ASCEXT_SBR, 11);
    bits.Write(AOT_SBR, 5);
    bits.Write(1, 1);
    FDK_BITSTREAM reader = bits.MakeReader();
    CSTpCallBacks callbacks = {};

    EXPECT_EQ(AudioSpecificConfig_ExtensionParse_for_test(&asc, &reader,
                                                          &callbacks),
              TRANSPORTDEC_PARSE_ERROR);
  }
}

}  // namespace
