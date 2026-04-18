#include <array>
#include <vector>

#include <gtest/gtest.h>

#include "tpdec_lib.h"

#undef C_ALLOC_MEM
#define C_ALLOC_MEM(name, type, num)                    \
  static type *Get##name(int n) {                       \
    FDK_ASSERT((n) == 0);                               \
    return ((type *)FDKcalloc(num, sizeof(type)));      \
  }                                                     \
  static void Free##name(type **p) {                    \
    if (p != NULL) {                                    \
      FDKfree(*p);                                      \
      *p = NULL;                                        \
    }                                                   \
  }                                                     \
  static UINT GetRequiredMem##name(void) {              \
    return ALGN_SIZE_EXTRES((num) * sizeof(type));      \
  }

#define Ram_TransportDecoder Ram_TransportDecoder_for_test
#define Ram_TransportDecoderBuffer Ram_TransportDecoderBuffer_for_test
#define transportDec_Open transportDec_Open_for_test
#define transportDec_OutOfBandConfig transportDec_OutOfBandConfig_for_test
#define transportDec_InBandConfig transportDec_InBandConfig_for_test
#define transportDec_RegisterAscCallback \
  transportDec_RegisterAscCallback_for_test
#define transportDec_RegisterFreeMemCallback \
  transportDec_RegisterFreeMemCallback_for_test
#define transportDec_RegisterCtrlCFGChangeCallback \
  transportDec_RegisterCtrlCFGChangeCallback_for_test
#define transportDec_RegisterSscCallback \
  transportDec_RegisterSscCallback_for_test
#define transportDec_RegisterSbrCallback \
  transportDec_RegisterSbrCallback_for_test
#define transportDec_RegisterUsacCallback \
  transportDec_RegisterUsacCallback_for_test
#define transportDec_RegisterUniDrcConfigCallback \
  transportDec_RegisterUniDrcConfigCallback_for_test
#define transportDec_FillData transportDec_FillData_for_test
#define transportDec_GetBitstream transportDec_GetBitstream_for_test
#define transportDec_GetFormat transportDec_GetFormat_for_test
#define transportDec_GetBufferFullness transportDec_GetBufferFullness_for_test
#define transportDec_ReadAccessUnit transportDec_ReadAccessUnit_for_test
#define transportDec_GetAsc transportDec_GetAsc_for_test
#define transportDec_GetAuBitsRemaining \
  transportDec_GetAuBitsRemaining_for_test
#define transportDec_GetAuBitsTotal transportDec_GetAuBitsTotal_for_test
#define transportDec_GetMissingAccessUnitCount \
  transportDec_GetMissingAccessUnitCount_for_test
#define transportDec_EndAccessUnit transportDec_EndAccessUnit_for_test
#define transportDec_SetParam transportDec_SetParam_for_test
#define transportDec_GetNrOfSubFrames transportDec_GetNrOfSubFrames_for_test
#define transportDec_Close transportDec_Close_for_test
#define transportDec_GetLibInfo transportDec_GetLibInfo_for_test
#define transportDec_CrcStartReg transportDec_CrcStartReg_for_test
#define transportDec_CrcEndReg transportDec_CrcEndReg_for_test
#define transportDec_CrcCheck transportDec_CrcCheck_for_test
#define transportDec_DrmRawSdcAudioConfig_Check \
  transportDec_DrmRawSdcAudioConfig_Check_for_test
void transportDec_Close_for_test(HANDLE_TRANSPORTDEC *phTp);
TRANSPORTDEC_ERROR transportDec_EndAccessUnit_for_test(HANDLE_TRANSPORTDEC hTp);
#include "../../libMpegTPDec/src/tpdec_lib.cpp"
#undef transportDec_DrmRawSdcAudioConfig_Check
#undef transportDec_CrcCheck
#undef transportDec_CrcEndReg
#undef transportDec_CrcStartReg
#undef transportDec_GetLibInfo
#undef transportDec_Close
#undef transportDec_GetNrOfSubFrames
#undef transportDec_SetParam
#undef transportDec_EndAccessUnit
#undef transportDec_GetMissingAccessUnitCount
#undef transportDec_GetAuBitsTotal
#undef transportDec_GetAuBitsRemaining
#undef transportDec_ReadAccessUnit
#undef transportDec_GetBufferFullness
#undef transportDec_GetFormat
#undef transportDec_GetBitstream
#undef transportDec_FillData
#undef transportDec_RegisterUniDrcConfigCallback
#undef transportDec_RegisterUsacCallback
#undef transportDec_RegisterSbrCallback
#undef transportDec_RegisterSscCallback
#undef transportDec_RegisterCtrlCFGChangeCallback
#undef transportDec_RegisterFreeMemCallback
#undef transportDec_RegisterAscCallback
#undef transportDec_InBandConfig
#undef transportDec_OutOfBandConfig
#undef transportDec_Open
#undef Ram_TransportDecoderBuffer
#undef Ram_TransportDecoder
#undef C_ALLOC_MEM

namespace {

struct TransportHandle {
  explicit TransportHandle(TRANSPORT_TYPE format, UINT flags = 0,
                           UINT layers = 1)
      : handle(transportDec_Open_for_test(format, flags, layers)) {}

  ~TransportHandle() { transportDec_Close_for_test(&handle); }

  HANDLE_TRANSPORTDEC handle = nullptr;
};

INT UpdateConfigCallback(void *, const CSAudioSpecificConfig *, const UCHAR,
                         UCHAR *configChanged) {
  *configChanged = 0;
  return 0;
}

INT FreeMemCallback(void *, const CSAudioSpecificConfig *) { return 0; }

INT CtrlConfigCallback(void *, const CCtrlCFGChange *) { return 0; }

INT SscCallback(void *, HANDLE_FDK_BITSTREAM, const AUDIO_OBJECT_TYPE,
                const INT, const INT, const INT, const INT, const INT,
                const INT, const UCHAR, UCHAR *) {
  return 0;
}

INT SbrCallback(void *, HANDLE_FDK_BITSTREAM, const INT, const INT, const INT,
                const AUDIO_OBJECT_TYPE, const MP4_ELEMENT_ID, const INT,
                const UCHAR, const UCHAR, const UCHAR, UCHAR *, const INT) {
  return 0;
}

INT UsacCallback(void *, HANDLE_FDK_BITSTREAM) { return 0; }

INT UniDrcCallback(void *, HANDLE_FDK_BITSTREAM, const INT, const INT,
                  const INT, const INT, const AUDIO_OBJECT_TYPE) {
  return 0;
}

}  // namespace

TEST(TransportDecOpenTest,
     InitializesFormatSpecificStateAndRejectsUnsupportedInputs) {
  TransportHandle adts(TT_MP4_ADTS, TP_FLAG_MPEG4);
  ASSERT_NE(adts.handle, nullptr);
  EXPECT_EQ(transportDec_GetFormat_for_test(adts.handle), TT_MP4_ADTS);
  EXPECT_EQ(adts.handle->parser.adts.decoderCanDoMpeg4, 1);
  EXPECT_EQ(adts.handle->parser.adts.BufferFullnesStartFlag, 1);
  EXPECT_EQ(adts.handle->numberOfRawDataBlocks, 0);
  EXPECT_NE(adts.handle->bsBuffer, nullptr);

  TransportHandle latm(TT_MP4_LATM_MCP0);
  ASSERT_NE(latm.handle, nullptr);
  EXPECT_EQ(latm.handle->parser.latm.usacExplicitCfgChanged, 0);
  EXPECT_EQ(latm.handle->parser.latm.applyAsc, 1);

  TransportHandle loas(TT_MP4_LOAS);
  ASSERT_NE(loas.handle, nullptr);
  EXPECT_EQ(loas.handle->parser.latm.applyAsc, 1);

  TransportHandle drm(TT_DRM);
  EXPECT_NE(drm.handle, nullptr);

  TransportHandle too_many_layers(TT_MP4_RAW, 0, 2);
  EXPECT_EQ(too_many_layers.handle, nullptr);

  TransportHandle unknown(static_cast<TRANSPORT_TYPE>(99));
  EXPECT_EQ(unknown.handle, nullptr);
}

TEST(TransportDecCallbackRegistrationTest,
     StoresCallbacksAndRejectsNullDecoderHandles) {
  TransportHandle decoder(TT_MP4_RAW);
  ASSERT_NE(decoder.handle, nullptr);
  int token = 7;
  UINT loudness_position[3] = {};

  EXPECT_EQ(transportDec_RegisterAscCallback_for_test(
                nullptr, UpdateConfigCallback, &token),
            -1);
  EXPECT_EQ(transportDec_RegisterAscCallback_for_test(
                decoder.handle, UpdateConfigCallback, &token),
            0);
  EXPECT_EQ(decoder.handle->callbacks.cbUpdateConfig, UpdateConfigCallback);
  EXPECT_EQ(decoder.handle->callbacks.cbUpdateConfigData, &token);

  EXPECT_EQ(transportDec_RegisterFreeMemCallback_for_test(
                decoder.handle, FreeMemCallback, &token),
            0);
  EXPECT_EQ(transportDec_RegisterCtrlCFGChangeCallback_for_test(
                decoder.handle, CtrlConfigCallback, &token),
            0);
  EXPECT_EQ(transportDec_RegisterSscCallback_for_test(decoder.handle,
                                                      SscCallback, &token),
            0);
  EXPECT_EQ(transportDec_RegisterSbrCallback_for_test(decoder.handle,
                                                      SbrCallback, &token),
            0);
  EXPECT_EQ(transportDec_RegisterUsacCallback_for_test(decoder.handle,
                                                       UsacCallback, &token),
            0);
  EXPECT_EQ(transportDec_RegisterUniDrcConfigCallback_for_test(
                decoder.handle, UniDrcCallback, &token, loudness_position),
            0);

  EXPECT_EQ(decoder.handle->callbacks.cbFreeMem, FreeMemCallback);
  EXPECT_EQ(decoder.handle->callbacks.cbCtrlCFGChange, CtrlConfigCallback);
  EXPECT_EQ(decoder.handle->callbacks.cbSsc, SscCallback);
  EXPECT_EQ(decoder.handle->callbacks.cbSbr, SbrCallback);
  EXPECT_EQ(decoder.handle->callbacks.cbUsac, UsacCallback);
  EXPECT_EQ(decoder.handle->callbacks.cbUniDrc, UniDrcCallback);
  EXPECT_EQ(decoder.handle->pLoudnessInfoSetPosition, loudness_position);
}

TEST(TransportDecFillDataTest,
     HandlesPacketCapacityEmptyStreamsAndContinuedRawBlocks) {
  TransportHandle raw(TT_MP4_RAW);
  ASSERT_NE(raw.handle, nullptr);
  std::array<UCHAR, 4> packet = {0x11, 0x22, 0x33, 0x44};
  UINT bytes_valid = packet.size();

  EXPECT_EQ(transportDec_FillData_for_test(raw.handle, packet.data(),
                                           packet.size(), &bytes_valid, 0),
            TRANSPORTDEC_OK);
  EXPECT_EQ(bytes_valid, 0U);
  EXPECT_EQ(FDKgetValidBits(transportDec_GetBitstream_for_test(raw.handle, 0)),
            32);

  std::vector<UCHAR> oversized((8192 * 4) + 1, 0x55);
  bytes_valid = oversized.size();
  EXPECT_EQ(transportDec_FillData_for_test(raw.handle, oversized.data(),
                                           oversized.size(), &bytes_valid, 0),
            TRANSPORTDEC_TOO_MANY_BITS);
  EXPECT_EQ(bytes_valid, 1U);

  TransportHandle adts(TT_MP4_ADTS);
  ASSERT_NE(adts.handle, nullptr);
  bytes_valid = 0;
  EXPECT_EQ(transportDec_FillData_for_test(adts.handle, packet.data(),
                                           packet.size(), &bytes_valid, 0),
            TRANSPORTDEC_OK);

  adts.handle->numberOfRawDataBlocks = 1;
  adts.handle->globalFramePos = 7;
  bytes_valid = 2;
  EXPECT_EQ(transportDec_FillData_for_test(adts.handle, packet.data(),
                                           packet.size(), &bytes_valid, 0),
            TRANSPORTDEC_OK);
  EXPECT_EQ(bytes_valid, 0U);
  EXPECT_EQ(adts.handle->globalFramePos, 23U);
  EXPECT_EQ(adts.handle->accessUnitAnchor[0], 16U);

  EXPECT_EQ(transportDec_FillData_for_test(nullptr, packet.data(),
                                           packet.size(), &bytes_valid, 0),
            TRANSPORTDEC_INVALID_PARAMETER);
  EXPECT_EQ(transportDec_FillData_for_test(adts.handle, packet.data(),
                                           packet.size(), &bytes_valid, 1),
            TRANSPORTDEC_INVALID_PARAMETER);
}

TEST(TransportDecStateQueryTest,
     ReportsBufferFullnessAccessUnitBitsAndSubFrameCounts) {
  TransportHandle adts(TT_MP4_ADTS);
  ASSERT_NE(adts.handle, nullptr);
  adts.handle->parser.adts.bs.adts_fullness = 0x7ff;
  EXPECT_EQ(transportDec_GetBufferFullness_for_test(adts.handle), -1);

  adts.handle->parser.adts.bs.frame_length = 10;
  adts.handle->parser.adts.bs.adts_fullness = 1;
  adts.handle->parser.adts.bs.channel_config = 2;
  EXPECT_EQ(transportDec_GetBufferFullness_for_test(adts.handle), 144);

  adts.handle->parser.adts.bs.num_raw_blocks = 3;
  EXPECT_EQ(transportDec_GetNrOfSubFrames_for_test(adts.handle), 3U);

  std::array<UCHAR, 2> packet = {0xAA, 0xBB};
  UINT bytes_valid = packet.size();
  ASSERT_EQ(transportDec_FillData_for_test(adts.handle, packet.data(),
                                           packet.size(), &bytes_valid, 0),
            TRANSPORTDEC_OK);
  adts.handle->accessUnitAnchor[0] = 16;
  adts.handle->auLength[0] = 20;
  EXPECT_EQ(transportDec_GetAuBitsRemaining_for_test(adts.handle, 0), 20);
  EXPECT_EQ(transportDec_GetAuBitsTotal_for_test(adts.handle, 0), 20);

  INT missing_access_units = -1;
  adts.handle->missingAccessUnits = 5;
  EXPECT_EQ(transportDec_GetMissingAccessUnitCount_for_test(
                &missing_access_units, adts.handle),
            TRANSPORTDEC_OK);
  EXPECT_EQ(missing_access_units, 5);

  CSAudioSpecificConfig asc = {};
  adts.handle->asc[0].m_aot = AOT_AAC_LC;
  EXPECT_EQ(transportDec_GetAsc_for_test(adts.handle, 0, &asc),
            TRANSPORTDEC_OK);
  EXPECT_EQ(asc.m_aot, AOT_AAC_LC);
  EXPECT_EQ(transportDec_GetAsc_for_test(nullptr, 0, &asc),
            TRANSPORTDEC_INVALID_PARAMETER);
  EXPECT_EQ(transportDec_GetNrOfSubFrames_for_test(nullptr), 0U);

  TransportHandle loas(TT_MP4_LOAS);
  ASSERT_NE(loas.handle, nullptr);
  loas.handle->parser.latm.m_linfo[0][0].m_bufferFullness = 7;
  loas.handle->parser.latm.m_noSubFrames = 2;
  EXPECT_EQ(transportDec_GetBufferFullness_for_test(loas.handle), 7);
  EXPECT_EQ(transportDec_GetNrOfSubFrames_for_test(loas.handle), 2U);
}

TEST(TransportDecSetParamTest, UpdatesFlagsFieldsAndResetState) {
  TransportHandle decoder(TT_MP4_RAW);
  ASSERT_NE(decoder.handle, nullptr);

  EXPECT_EQ(transportDec_SetParam_for_test(nullptr, TPDEC_PARAM_SET_BITRATE, 1),
            TRANSPORTDEC_INVALID_PARAMETER);
  EXPECT_EQ(transportDec_SetParam_for_test(decoder.handle,
                                           TPDEC_PARAM_MINIMIZE_DELAY, 1),
            TRANSPORTDEC_OK);
  EXPECT_NE(decoder.handle->flags & TPDEC_MINIMIZE_DELAY, 0U);
  EXPECT_EQ(transportDec_SetParam_for_test(decoder.handle,
                                           TPDEC_PARAM_MINIMIZE_DELAY, 0),
            TRANSPORTDEC_OK);
  EXPECT_EQ(decoder.handle->flags & TPDEC_MINIMIZE_DELAY, 0U);

  EXPECT_EQ(transportDec_SetParam_for_test(decoder.handle,
                                           TPDEC_PARAM_EARLY_CONFIG, 1),
            TRANSPORTDEC_OK);
  EXPECT_NE(decoder.handle->flags & TPDEC_EARLY_CONFIG, 0U);
  EXPECT_EQ(transportDec_SetParam_for_test(decoder.handle,
                                           TPDEC_PARAM_IGNORE_BUFFERFULLNESS, 1),
            TRANSPORTDEC_OK);
  EXPECT_NE(decoder.handle->flags & TPDEC_IGNORE_BUFFERFULLNESS, 0U);
  EXPECT_EQ(transportDec_SetParam_for_test(decoder.handle,
                                           TPDEC_PARAM_USE_ELEM_SKIPPING, 1),
            TRANSPORTDEC_OK);
  EXPECT_NE(decoder.handle->flags & TPDEC_USE_ELEM_SKIPPING, 0U);

  EXPECT_EQ(transportDec_SetParam_for_test(decoder.handle,
                                           TPDEC_PARAM_SET_BITRATE, 64000),
            TRANSPORTDEC_OK);
  EXPECT_EQ(decoder.handle->avgBitRate, 64000U);
  EXPECT_EQ(transportDec_SetParam_for_test(decoder.handle,
                                           TPDEC_PARAM_BURST_PERIOD, 80),
            TRANSPORTDEC_OK);
  EXPECT_EQ(decoder.handle->burstPeriod, 80U);
  EXPECT_EQ(transportDec_SetParam_for_test(decoder.handle,
                                           TPDEC_PARAM_TARGETLAYOUT, 6),
            TRANSPORTDEC_OK);
  EXPECT_EQ(decoder.handle->targetLayout, 6);
  EXPECT_EQ(transportDec_SetParam_for_test(
                decoder.handle, TPDEC_PARAM_FORCE_CONFIG_CHANGE, 0),
            TRANSPORTDEC_OK);
  EXPECT_EQ(decoder.handle->ctrlCFGChange[0].forceCfgChange,
            TPDEC_FORCE_CONFIG_CHANGE);

  decoder.handle->flags |= TPDEC_SYNCOK | TPDEC_LOST_FRAMES_PENDING |
                           TPDEC_CONFIG_FOUND;
  decoder.handle->missingAccessUnits = 4;
  decoder.handle->numberOfRawDataBlocks = 2;
  decoder.handle->globalFramePos = 9;
  decoder.handle->holdOffFrames = 3;
  decoder.handle->auLength[0] = 12;
  decoder.handle->accessUnitAnchor[0] = 8;

  EXPECT_EQ(transportDec_SetParam_for_test(decoder.handle, TPDEC_PARAM_RESET,
                                           0),
            TRANSPORTDEC_OK);
  EXPECT_EQ(decoder.handle->flags & TPDEC_SYNCOK, 0U);
  EXPECT_EQ(decoder.handle->flags & TPDEC_LOST_FRAMES_PENDING, 0U);
  EXPECT_EQ(decoder.handle->flags & TPDEC_CONFIG_FOUND, 0U);
  EXPECT_EQ(decoder.handle->missingAccessUnits, 0);
  EXPECT_EQ(decoder.handle->numberOfRawDataBlocks, 0);
  EXPECT_EQ(decoder.handle->globalFramePos, 0U);
  EXPECT_EQ(decoder.handle->holdOffFrames, 0U);
  EXPECT_EQ(decoder.handle->auLength[0], 0);
  EXPECT_EQ(decoder.handle->accessUnitAnchor[0], 0U);
}

TEST(TransportDecReadAndCrcTest,
     RawAccessUnitsAndUnsupportedCrcPathsReturnExpectedResults) {
  EXPECT_EQ(transportDec_ReadAccessUnit_for_test(nullptr, 0),
            TRANSPORTDEC_INVALID_PARAMETER);

  TransportHandle raw(TT_MP4_RAW);
  ASSERT_NE(raw.handle, nullptr);
  EXPECT_EQ(transportDec_ReadAccessUnit_for_test(raw.handle, 0),
            TRANSPORTDEC_NOT_ENOUGH_BITS);

  std::array<UCHAR, 3> packet = {0x11, 0x22, 0x33};
  UINT bytes_valid = packet.size();
  ASSERT_EQ(transportDec_FillData_for_test(raw.handle, packet.data(),
                                           packet.size(), &bytes_valid, 0),
            TRANSPORTDEC_OK);
  EXPECT_EQ(transportDec_ReadAccessUnit_for_test(raw.handle, 0),
            TRANSPORTDEC_OK);
  EXPECT_EQ(raw.handle->auLength[0], 24);
  EXPECT_NE(raw.handle->flags & TPDEC_SYNCOK, 0U);
  EXPECT_EQ(transportDec_EndAccessUnit_for_test(raw.handle), TRANSPORTDEC_OK);
  EXPECT_EQ(transportDec_CrcStartReg_for_test(raw.handle, 0), -1);
  transportDec_CrcEndReg_for_test(raw.handle, 0);
  EXPECT_EQ(transportDec_CrcCheck_for_test(raw.handle), TRANSPORTDEC_OK);
}

TEST(TransportDecLibInfoTest, FillsFirstFreeSlotAndRejectsFullTables) {
  EXPECT_EQ(transportDec_GetLibInfo_for_test(nullptr),
            TRANSPORTDEC_UNKOWN_ERROR);

  std::array<LIB_INFO, FDK_MODULE_LAST> info = {};
  FDKinitLibInfo(info.data());
  info[0].module_id = FDK_AACDEC;

  EXPECT_EQ(transportDec_GetLibInfo_for_test(info.data()), TRANSPORTDEC_OK);
  EXPECT_EQ(info[1].module_id, FDK_TPDEC);
  EXPECT_STREQ(info[1].title, TP_LIB_TITLE);
  EXPECT_NE(info[1].flags & CAPF_ADTS, 0U);
  EXPECT_NE(info[1].flags & CAPF_ADIF, 0U);
  EXPECT_NE(info[1].flags & CAPF_LATM, 0U);
  EXPECT_NE(info[1].flags & CAPF_LOAS, 0U);
  EXPECT_NE(info[1].flags & CAPF_RAWPACKETS, 0U);
  EXPECT_NE(info[1].flags & CAPF_DRM, 0U);

  for (LIB_INFO &entry : info) {
    entry.module_id = FDK_TPDEC;
  }
  EXPECT_EQ(transportDec_GetLibInfo_for_test(info.data()),
            TRANSPORTDEC_UNKOWN_ERROR);
}
