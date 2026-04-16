#include <array>

#include <gtest/gtest.h>

#include "FDK_bitstream.h"
#include "tpdec_adif.h"

namespace {

struct BitWriter {
  std::array<UCHAR, 64> buffer = {};
  UINT validBits = 0;

  void Write(UINT value, UINT numberOfBits) {
    for (int bit = static_cast<int>(numberOfBits) - 1; bit >= 0; bit--) {
      if ((value & (1U << bit)) != 0) {
        buffer[validBits / 8] |= 1U << (7 - (validBits % 8));
      }
      validBits++;
    }
  }

  void WriteZeros(UINT numberOfBits) {
    validBits += numberOfBits;
  }

  void AlignToByte() {
    const UINT padding = validBits % 8;
    if (padding != 0) {
      WriteZeros(8 - padding);
    }
  }

  FDK_BITSTREAM MakeBitstream() {
    FDK_BITSTREAM bitstream;
    FDKinitBitStream(&bitstream, buffer.data(), buffer.size(), validBits);
    return bitstream;
  }
};

void WriteString(BitWriter *writer, const char *value) {
  for (int i = 0; i < 4; i++) {
    writer->Write(static_cast<UCHAR>(value[i]), 8);
  }
}

void WriteEmptyPce(BitWriter *writer) {
  writer->Write(0, 4);
  writer->Write(1, 2);
  writer->Write(4, 4);
  writer->Write(0, 4);
  writer->Write(0, 4);
  writer->Write(0, 4);
  writer->Write(0, 2);
  writer->Write(0, 3);
  writer->Write(0, 4);
  writer->Write(0, 1);
  writer->Write(0, 1);
  writer->Write(0, 1);
  writer->AlignToByte();
  writer->Write(0, 8);
}

BitWriter MakeAdifHeader(const char *magic, bool copyrightPresent,
                         UINT bitstreamType, UINT bitRate) {
  BitWriter writer;
  WriteString(&writer, magic);
  writer.Write(copyrightPresent ? 1 : 0, 1);
  if (copyrightPresent) {
    writer.WriteZeros(72);
  }
  writer.Write(1, 1);
  writer.Write(0, 1);
  writer.Write(bitstreamType, 1);
  writer.Write(bitRate, 23);
  writer.Write(0, 4);
  if (bitstreamType == 0) {
    writer.WriteZeros(20);
  }
  WriteEmptyPce(&writer);
  return writer;
}

TRANSPORTDEC_ERROR Decode(BitWriter *writer, CAdifHeader *header,
                          CProgramConfig *pce) {
  FDK_BITSTREAM bitstream = writer->MakeBitstream();
  return adifRead_DecodeHeader(header, pce, &bitstream);
}

}  // namespace

TEST(AdifReadDecodeHeaderTest, RejectsHeadersShorterThanMinimumLength) {
  BitWriter writer;
  writer.WriteZeros(MIN_ADIF_HEADERLENGTH - 1);
  CAdifHeader header = {};
  CProgramConfig pce = {};

  const TRANSPORTDEC_ERROR result = Decode(&writer, &header, &pce);

  EXPECT_EQ(result, TRANSPORTDEC_NOT_ENOUGH_BITS);
}

TEST(AdifReadDecodeHeaderTest, RejectsHeaderWhenFirstMagicByteDiffers) {
  BitWriter writer = MakeAdifHeader("XDIF", false, 0, 0x12345);
  CAdifHeader header = {};
  CProgramConfig pce = {};

  const TRANSPORTDEC_ERROR result = Decode(&writer, &header, &pce);

  EXPECT_EQ(result, TRANSPORTDEC_SYNC_ERROR);
}

TEST(AdifReadDecodeHeaderTest, RejectsHeaderWhenSecondMagicByteDiffers) {
  BitWriter writer = MakeAdifHeader("AXIF", false, 0, 0x12345);
  CAdifHeader header = {};
  CProgramConfig pce = {};

  const TRANSPORTDEC_ERROR result = Decode(&writer, &header, &pce);

  EXPECT_EQ(result, TRANSPORTDEC_SYNC_ERROR);
}

TEST(AdifReadDecodeHeaderTest, RejectsHeaderWhenThirdMagicByteDiffers) {
  BitWriter writer = MakeAdifHeader("ADXF", false, 0, 0x12345);
  CAdifHeader header = {};
  CProgramConfig pce = {};

  const TRANSPORTDEC_ERROR result = Decode(&writer, &header, &pce);

  EXPECT_EQ(result, TRANSPORTDEC_SYNC_ERROR);
}

TEST(AdifReadDecodeHeaderTest, RejectsHeaderWhenFourthMagicByteDiffers) {
  BitWriter writer = MakeAdifHeader("ADIX", false, 0, 0x12345);
  CAdifHeader header = {};
  CProgramConfig pce = {};

  const TRANSPORTDEC_ERROR result = Decode(&writer, &header, &pce);

  EXPECT_EQ(result, TRANSPORTDEC_SYNC_ERROR);
}

TEST(AdifReadDecodeHeaderTest, DecodesConstantRateHeaderWithoutCopyrightId) {
  BitWriter writer = MakeAdifHeader("ADIF", false, 0, 0x12345);
  CAdifHeader header = {};
  CProgramConfig pce = {};

  const TRANSPORTDEC_ERROR result = Decode(&writer, &header, &pce);

  EXPECT_EQ(result, TRANSPORTDEC_OK);
  EXPECT_EQ(header.CopyrightIdPresent, 0);
  EXPECT_EQ(header.OriginalCopy, 1);
  EXPECT_EQ(header.Home, 0);
  EXPECT_EQ(header.BitstreamType, 0);
  EXPECT_EQ(header.BitRate, 0x12345U);
  EXPECT_EQ(header.NumProgramConfigElements, 1);
}

TEST(AdifReadDecodeHeaderTest, DecodesVariableRateHeaderWithCopyrightId) {
  BitWriter writer = MakeAdifHeader("ADIF", true, 1, 0x54321);
  CAdifHeader header = {};
  CProgramConfig pce = {};

  const TRANSPORTDEC_ERROR result = Decode(&writer, &header, &pce);

  EXPECT_EQ(result, TRANSPORTDEC_OK);
  EXPECT_EQ(header.CopyrightIdPresent, 1);
  EXPECT_EQ(header.BitstreamType, 1);
  EXPECT_EQ(header.BitRate, 0x54321U);
  EXPECT_EQ(header.NumProgramConfigElements, 1);
}
