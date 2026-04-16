#include <array>

#include <gtest/gtest.h>

#include "tpdec_adif.h"
#include "tpenc_adif.h"

namespace {

ADIF_INFO MakeAdifInfo(INT bitRate) {
  ADIF_INFO adif = {};
  adif.cm = MODE_1;
  adif.samplingRate = 44100;
  adif.bitRate = bitRate;
  adif.profile = 1;
  return adif;
}

FDK_BITSTREAM MakeWriter(std::array<UCHAR, 64> *buffer) {
  FDK_BITSTREAM bitstream;
  FDKinitBitStream(&bitstream, buffer->data(), buffer->size(), 0, BS_WRITER);
  return bitstream;
}

CAdifHeader DecodeHeader(std::array<UCHAR, 64> *buffer, UINT validBits) {
  FDK_BITSTREAM reader;
  FDKinitBitStream(&reader, buffer->data(), buffer->size(), validBits);
  CAdifHeader header = {};
  CProgramConfig pce = {};
  EXPECT_EQ(adifRead_DecodeHeader(&header, &pce, &reader), TRANSPORTDEC_OK);
  return header;
}

}  // namespace

TEST(AdifWriteEncodeHeaderTest, LeavesBitstreamEmptyWhenHeaderAlreadyWritten) {
  std::array<UCHAR, 64> buffer = {};
  FDK_BITSTREAM bitstream = MakeWriter(&buffer);
  ADIF_INFO adif = MakeAdifInfo(64000);
  adif.headerWritten = 1;

  const int result = adifWrite_EncodeHeader(&adif, &bitstream, 0);

  EXPECT_EQ(result, 0);
  EXPECT_EQ(FDKgetValidBits(&bitstream), 0U);
}

TEST(AdifWriteEncodeHeaderTest, WritesConstantRateHeaderWithBufferFullness) {
  std::array<UCHAR, 64> buffer = {};
  FDK_BITSTREAM bitstream = MakeWriter(&buffer);
  ADIF_INFO adif = MakeAdifInfo(64000);

  const int result = adifWrite_EncodeHeader(&adif, &bitstream, 0x12345);

  ASSERT_EQ(result, 0);
  EXPECT_EQ(adif.bVariableRate, 0);
  EXPECT_EQ(FDKgetValidBits(&bitstream),
            static_cast<UINT>(adifWrite_GetHeaderBits(&adif)));
  const CAdifHeader header = DecodeHeader(&buffer, FDKgetValidBits(&bitstream));
  EXPECT_EQ(header.BitstreamType, 0);
  EXPECT_EQ(header.BitRate, 64000U);
  EXPECT_EQ(header.NumProgramConfigElements, 1);
}

TEST(AdifWriteEncodeHeaderTest, WritesVariableRateHeaderWithoutBufferFullness) {
  std::array<UCHAR, 64> buffer = {};
  FDK_BITSTREAM bitstream = MakeWriter(&buffer);
  ADIF_INFO adif = MakeAdifInfo(96000);
  adif.pseudoSurroundEnable = 1;

  const int result =
      adifWrite_EncodeHeader(&adif, &bitstream, static_cast<INT>(0x1 << 20));

  ASSERT_EQ(result, 0);
  EXPECT_EQ(adif.bVariableRate, 1);
  EXPECT_EQ(FDKgetValidBits(&bitstream),
            static_cast<UINT>(adifWrite_GetHeaderBits(&adif)));
  const CAdifHeader header = DecodeHeader(&buffer, FDKgetValidBits(&bitstream));
  EXPECT_EQ(header.BitstreamType, 1);
  EXPECT_EQ(header.BitRate, 96000U);
}

TEST(AdifWriteGetHeaderBitsTest, ReturnsZeroWhenHeaderAlreadyWritten) {
  ADIF_INFO adif = MakeAdifInfo(64000);
  adif.headerWritten = 1;

  EXPECT_EQ(adifWrite_GetHeaderBits(&adif), 0);
}

TEST(AdifWriteGetHeaderBitsTest, ConstantRateHeaderIncludesBufferFullnessBits) {
  ADIF_INFO adif = MakeAdifInfo(64000);

  adif.bVariableRate = 0;
  const int constantRateBits = adifWrite_GetHeaderBits(&adif);
  adif.bVariableRate = 1;
  const int variableRateBits = adifWrite_GetHeaderBits(&adif);

  EXPECT_GE(constantRateBits - variableRateBits, 20);
}
