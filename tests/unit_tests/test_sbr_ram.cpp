#include <gtest/gtest.h>

#include "sbr_ram.h"

TEST(SbrRamTest, DecoderAllocationCanBeFreedAndCleared) {
  auto* decoder = GetRam_SbrDecoder(0);

  ASSERT_NE(decoder, nullptr);

  FreeRam_SbrDecoder(&decoder);

  EXPECT_EQ(decoder, nullptr);
  FreeRam_SbrDecoder(nullptr);
}

TEST(SbrRamTest, ElementAllocationSupportsLastValidIndex) {
  auto* element = GetRam_SbrDecElement(7);

  ASSERT_NE(element, nullptr);

  FreeRam_SbrDecElement(&element);

  EXPECT_EQ(element, nullptr);
  FreeRam_SbrDecElement(nullptr);
}

TEST(SbrRamTest, ChannelAllocationSupportsExtraChannelSlot) {
  auto* channel = GetRam_SbrDecChannel(8);

  ASSERT_NE(channel, nullptr);

  FreeRam_SbrDecChannel(&channel);

  EXPECT_EQ(channel, nullptr);
  FreeRam_SbrDecChannel(nullptr);
}

TEST(SbrRamTest, PsDecoderAllocationCanBeFreedAndCleared) {
  auto* psDecoder = GetRam_ps_dec(0);

  ASSERT_NE(psDecoder, nullptr);

  FreeRam_ps_dec(&psDecoder);

  EXPECT_EQ(psDecoder, nullptr);
  FreeRam_ps_dec(nullptr);
}
