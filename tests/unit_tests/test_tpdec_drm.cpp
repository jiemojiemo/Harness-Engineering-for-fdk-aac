#include <gtest/gtest.h>

#include "tpdec_drm.h"

namespace {

STRUCT_DRM MakeInitializedDrm() {
  STRUCT_DRM drm = {};
  drmRead_CrcInit(&drm);
  return drm;
}

}  // namespace

TEST(DrmReadCrcCheckTest, ReturnsOkWhenCalculatedCrcMatchesReadValue) {
  STRUCT_DRM drm = MakeInitializedDrm();
  drm.crcInfo.crcValue = 0x00;
  drm.crcReadValue = 0xFF;

  const TRANSPORTDEC_ERROR result = drmRead_CrcCheck(&drm);

  EXPECT_EQ(result, TRANSPORTDEC_OK);
}

TEST(DrmReadCrcCheckTest, ReturnsCrcErrorWhenCalculatedCrcDiffersFromReadValue) {
  STRUCT_DRM drm = MakeInitializedDrm();
  drm.crcInfo.crcValue = 0x00;
  drm.crcReadValue = 0x00;

  const TRANSPORTDEC_ERROR result = drmRead_CrcCheck(&drm);

  EXPECT_EQ(result, TRANSPORTDEC_CRC_ERROR);
}
