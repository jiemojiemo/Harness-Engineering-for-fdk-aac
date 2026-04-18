#include <cstring>

#include <gtest/gtest.h>

#include "ps_main.h"
#include "sbrenc_ram.h"

namespace {

PSENC_CONFIG MakeConfig(PSENC_STEREO_BANDS_CONFIG stereoBands =
                            PSENC_STEREO_BANDS_10,
                        PSENC_NENV_CONFIG maxEnvelopes = PSENC_NENV_2) {
  PSENC_CONFIG config = {};
  config.frameSize = 2048;
  config.qmfFilterMode = 0;
  config.sbrPsDelay = 0;
  config.nStereoBands = stereoBands;
  config.maxEnvelopes = maxEnvelopes;
  config.iidQuantErrorThreshold = FL2FXCONST_DBL(0.125f);
  return config;
}

class PsMainFixture : public ::testing::Test {
 protected:
  void SetUp() override {
    dynamicRamStorage_ = GetRam_SbrDynamic_RAM();
    ASSERT_NE(dynamicRamStorage_, nullptr);
    dynamicRam_ = reinterpret_cast<UCHAR*>(dynamicRamStorage_);
    std::memset(dynamicRam_, 0, SBR_ENC_DYN_RAM_SIZE);
  }

  void TearDown() override {
    if (handle_ != nullptr) {
      EXPECT_EQ(PSEnc_Destroy(&handle_), PSENC_OK);
    }
    FreeRam_SbrDynamic_RAM(&dynamicRamStorage_);
    dynamicRam_ = nullptr;
  }

  void Create() {
    ASSERT_EQ(PSEnc_Create(&handle_), PSENC_OK);
    ASSERT_NE(handle_, nullptr);
  }

  HANDLE_PARAMETRIC_STEREO handle_ = nullptr;
  FIXP_DBL* dynamicRamStorage_ = nullptr;
  UCHAR* dynamicRam_ = nullptr;
};

TEST(PsMainLifecycleTest, CreateRejectsNullHandlePointer) {
  EXPECT_EQ(PSEnc_Create(nullptr), PSENC_INVALID_HANDLE);
}

TEST(PsMainLifecycleTest, DestroyAcceptsNullHandlePointer) {
  EXPECT_EQ(PSEnc_Destroy(nullptr), PSENC_OK);
}

TEST(PsMainLifecycleTest, DestroyClearsCreatedHandle) {
  HANDLE_PARAMETRIC_STEREO handle = nullptr;

  ASSERT_EQ(PSEnc_Create(&handle), PSENC_OK);
  ASSERT_NE(handle, nullptr);

  EXPECT_EQ(PSEnc_Destroy(&handle), PSENC_OK);
  EXPECT_EQ(handle, nullptr);
}

TEST_F(PsMainFixture, InitRejectsNullHandle) {
  PSENC_CONFIG config = MakeConfig();

  EXPECT_EQ(PSEnc_Init(nullptr, &config, 32, 64, dynamicRam_),
            PSENC_INVALID_HANDLE);
}

TEST_F(PsMainFixture, InitRejectsNullConfig) {
  Create();

  EXPECT_EQ(PSEnc_Init(handle_, nullptr, 32, 64, dynamicRam_),
            PSENC_INVALID_HANDLE);
}

TEST_F(PsMainFixture, InitRejectsUnknownStereoBandMode) {
  Create();
  PSENC_CONFIG config =
      MakeConfig(static_cast<PSENC_STEREO_BANDS_CONFIG>(99), PSENC_NENV_2);

  EXPECT_EQ(PSEnc_Init(handle_, &config, 32, 64, dynamicRam_), PSENC_INIT_ERROR);
}

TEST_F(PsMainFixture, InitClampsOutOfRangeEnvelopeCountToDefault) {
  Create();
  PSENC_CONFIG config = MakeConfig(
      PSENC_STEREO_BANDS_10, static_cast<PSENC_NENV_CONFIG>(PSENC_NENV_MAX + 1));

  ASSERT_EQ(PSEnc_Init(handle_, &config, 32, 64, dynamicRam_), PSENC_OK);

  EXPECT_EQ(config.maxEnvelopes, PSENC_NENV_DEFAULT);
  EXPECT_EQ(handle_->maxEnvelopes, PSENC_NENV_DEFAULT);
  EXPECT_EQ(handle_->initPS, 1);
  EXPECT_EQ(handle_->noQmfSlots, 32);
  EXPECT_EQ(handle_->noQmfBands, 64);
  EXPECT_EQ(handle_->psOut[0].enablePSHeader, 1);
  EXPECT_NE(handle_->pHybridData[HYBRID_READ_OFFSET][0][0], nullptr);
  EXPECT_NE(handle_->pHybridData[HYBRID_READ_OFFSET][1][1], nullptr);
}

TEST_F(PsMainFixture, InitKeepsValidEnvelopeCount) {
  Create();
  PSENC_CONFIG config = MakeConfig(PSENC_STEREO_BANDS_20, PSENC_NENV_4);

  ASSERT_EQ(PSEnc_Init(handle_, &config, 32, 64, dynamicRam_), PSENC_OK);

  EXPECT_EQ(config.maxEnvelopes, PSENC_NENV_4);
  EXPECT_EQ(handle_->maxEnvelopes, PSENC_NENV_4);
  EXPECT_EQ(handle_->hPsEncode->psEncMode, PS_BANDS_MID);
}

TEST(PsMainBitstreamTest, WriteDataReturnsZeroForNullHandle) {
  EXPECT_EQ(FDKsbrEnc_PSEnc_WritePSData(nullptr, nullptr), 0);
}

TEST_F(PsMainFixture, WriteDataCountsInitializedHeaderBitsWithoutBitstream) {
  Create();
  PSENC_CONFIG config = MakeConfig();
  ASSERT_EQ(PSEnc_Init(handle_, &config, 32, 64, dynamicRam_), PSENC_OK);

  EXPECT_GT(FDKsbrEnc_PSEnc_WritePSData(handle_, nullptr), 0);
}

}  // namespace
