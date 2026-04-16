#include <gtest/gtest.h>

#include "aacdecoder_lib.h"
#include "aacenc_lib.h"

TEST(FdkAacSmokeTest, DecoderOpenCloseWorks) {
  HANDLE_AACDECODER decoder = aacDecoder_Open(TT_MP4_RAW, 1);

  ASSERT_NE(decoder, nullptr);
  EXPECT_NE(aacDecoder_GetStreamInfo(decoder), nullptr);

  aacDecoder_Close(decoder);
}

TEST(FdkAacSmokeTest, EncoderOpenCloseWorks) {
  HANDLE_AACENCODER encoder = nullptr;

  ASSERT_EQ(aacEncOpen(&encoder, 0, 0), AACENC_OK);
  ASSERT_NE(encoder, nullptr);
  EXPECT_EQ(aacEncClose(&encoder), AACENC_OK);
  EXPECT_EQ(encoder, nullptr);
}
