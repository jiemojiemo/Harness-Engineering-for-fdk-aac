#include <gtest/gtest.h>

#include "FDK_audio.h"

TEST(FDKinitLibInfoTest, MarksEverySlotAsEmpty) {
  LIB_INFO info[FDK_MODULE_LAST];

  FDKinitLibInfo(info);

  EXPECT_EQ(info[0].module_id, FDK_NONE);
  EXPECT_EQ(info[FDK_MODULE_LAST - 1].module_id, FDK_NONE);
}

TEST(FDKlibInfoGetCapabilitiesTest, ReturnsFlagsForMatchingModule) {
  LIB_INFO info[FDK_MODULE_LAST] = {};
  info[0].module_id = FDK_AACDEC;
  info[0].flags = CAPF_AAC_LC | CAPF_AAC_DRC;

  EXPECT_EQ(FDKlibInfo_getCapabilities(info, FDK_AACDEC),
            static_cast<UINT>(CAPF_AAC_LC | CAPF_AAC_DRC));
}

TEST(FDKlibInfoGetCapabilitiesTest, ReturnsZeroWhenModuleIsAbsent) {
  LIB_INFO info[FDK_MODULE_LAST] = {};
  info[0].module_id = FDK_AACDEC;
  info[0].flags = CAPF_AAC_LC;

  EXPECT_EQ(FDKlibInfo_getCapabilities(info, FDK_AACENC), static_cast<UINT>(0));
}

TEST(FDKlibInfoLookupTest, ReturnsFirstEmptySlot) {
  LIB_INFO info[FDK_MODULE_LAST] = {};
  info[0].module_id = FDK_AACDEC;
  info[1].module_id = FDK_AACENC;

  EXPECT_EQ(FDKlibInfo_lookup(info, FDK_TPDEC), 2);
}

TEST(FDKlibInfoLookupTest, ReturnsErrorWhenModuleAlreadyExists) {
  LIB_INFO info[FDK_MODULE_LAST] = {};
  info[0].module_id = FDK_AACDEC;

  EXPECT_EQ(FDKlibInfo_lookup(info, FDK_AACDEC), -1);
}

TEST(FDKlibInfoLookupTest, ReturnsErrorWhenTableIsFull) {
  LIB_INFO info[FDK_MODULE_LAST] = {};
  for (int i = 0; i < FDK_MODULE_LAST; i++) {
    info[i].module_id = FDK_SYSLIB;
  }

  EXPECT_EQ(FDKlibInfo_lookup(info, FDK_AACDEC), -1);
}
