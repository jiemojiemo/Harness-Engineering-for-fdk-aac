#include <array>

#include <gtest/gtest.h>

#include "FDK_qmf_domain.h"

namespace {

constexpr int kBands = 4;
constexpr int kSlots = 2;
constexpr int kWorkSectionSize = 64;

void FillRequestedConfig(FDK_QMF_DOMAIN_GC* gc, UCHAR analysis_bands,
                         USHORT synthesis_bands, UCHAR time_slots,
                         UCHAR overlap_slots) {
  gc->nInputChannels_requested = 1;
  gc->nOutputChannels_requested = 1;
  gc->nQmfProcChannels_requested = 1;
  gc->nQmfProcBands_requested = 64;
  gc->nBandsAnalysis_requested = analysis_bands;
  gc->nBandsSynthesis_requested = synthesis_bands;
  gc->nQmfTimeSlots_requested = time_slots;
  gc->nQmfOvTimeSlots_requested = overlap_slots;
}

TEST(FDKQmfDomainConfigTest, ClearRequestedResetsOnlyPendingFields) {
  FDK_QMF_DOMAIN_GC gc = {};
  gc.qmfDomainExplicitConfig = 1;
  gc.flags = QMF_FLAG_CLDFB;
  gc.flags_requested = QMF_FLAG_MPSLDFB;
  gc.nInputChannels = 2;
  gc.nInputChannels_requested = 3;
  gc.nOutputChannels_requested = 4;
  gc.parkChannel_requested = 1;
  gc.nBandsAnalysis_requested = 32;
  gc.nBandsSynthesis_requested = 64;
  gc.nQmfTimeSlots_requested = 16;
  gc.nQmfOvTimeSlots_requested = 3;
  gc.nQmfProcBands_requested = 64;
  gc.nQmfProcChannels_requested = 2;

  FDK_QmfDomain_ClearRequested(&gc);

  EXPECT_EQ(gc.qmfDomainExplicitConfig, 0);
  EXPECT_EQ(gc.flags, static_cast<UINT>(QMF_FLAG_CLDFB));
  EXPECT_EQ(gc.nInputChannels, 2);
  EXPECT_EQ(gc.flags_requested, 0u);
  EXPECT_EQ(gc.nInputChannels_requested, 0);
  EXPECT_EQ(gc.nOutputChannels_requested, 0);
  EXPECT_EQ(gc.parkChannel_requested, 0);
  EXPECT_EQ(gc.nBandsAnalysis_requested, 0);
  EXPECT_EQ(gc.nBandsSynthesis_requested, 0);
  EXPECT_EQ(gc.nQmfTimeSlots_requested, 0);
  EXPECT_EQ(gc.nQmfOvTimeSlots_requested, 0);
  EXPECT_EQ(gc.nQmfProcBands_requested, 0);
  EXPECT_EQ(gc.nQmfProcChannels_requested, 0);
}

TEST(FDKQmfDomainConfigTest, ConfigureRejectsInconsistentRequests) {
  FDK_QMF_DOMAIN domain = {};

  domain.globalConf.nQmfProcChannels_requested = 1;
  domain.globalConf.nQmfProcBands_requested = 32;
  EXPECT_EQ(FDK_QmfDomain_Configure(&domain), QMF_DOMAIN_INIT_ERROR);

  domain = {};
  domain.globalConf.nQmfProcChannels_requested = 1;
  domain.globalConf.nQmfProcBands_requested = 64;
  domain.globalConf.nBandsAnalysis_requested = 65;
  EXPECT_EQ(FDK_QmfDomain_Configure(&domain), QMF_DOMAIN_INIT_ERROR);

  domain = {};
  domain.globalConf.nQmfProcChannels_requested = 5;
  domain.globalConf.nQmfProcBands_requested = 64;
  domain.globalConf.nQmfTimeSlots_requested = 64;
  EXPECT_EQ(FDK_QmfDomain_Configure(&domain), QMF_DOMAIN_OUT_OF_MEMORY);
}

TEST(FDKQmfDomainConfigTest, ConfigureAllocatesInitializesAndClearsDomain) {
  FDK_QMF_DOMAIN domain = {};
  FillRequestedConfig(&domain.globalConf, QMF_DOMAIN_ANALYSIS_QMF_BANDS_32, 32,
                      QMF_DOMAIN_TIMESLOTS_16, QMF_DOMAIN_OV_TIMESLOTS_16);

  ASSERT_EQ(FDK_QmfDomain_Configure(&domain), QMF_DOMAIN_OK);

  EXPECT_EQ(domain.globalConf.nInputChannels, 1);
  EXPECT_EQ(domain.globalConf.nOutputChannels, 1);
  EXPECT_EQ(domain.globalConf.nBandsAnalysis, 32);
  EXPECT_EQ(domain.globalConf.nBandsSynthesis, 32);
  EXPECT_EQ(domain.globalConf.nQmfProcChannels, 1);
  EXPECT_NE(domain.globalConf.pWorkBuffer[0], nullptr);
  EXPECT_NE(domain.QmfDomainIn[0].pAnaQmfStates, nullptr);
  EXPECT_NE(domain.QmfDomainIn[0].pOverlapBuffer, nullptr);
  EXPECT_NE(domain.QmfDomainIn[0].hQmfSlotsReal, nullptr);
  EXPECT_NE(domain.QmfDomainIn[0].hQmfSlotsImag, nullptr);
  EXPECT_NE(domain.QmfDomainOut[0].pSynQmfStates, nullptr);
  EXPECT_EQ(FDK_QmfDomain_IsInitialized(&domain), 1);
  EXPECT_NE(domain.globalConf.flags & QMF_FLAG_DOWNSAMPLED, 0u);

  domain.globalConf.flags = QMF_FLAG_CLDFB;
  EXPECT_EQ(FDK_QmfDomain_InitFilterBank(&domain, QMF_FLAG_MPSLDFB), 0);
  EXPECT_EQ(domain.globalConf.flags & QMF_FLAG_CLDFB, 0u);
  EXPECT_NE(domain.globalConf.flags & QMF_FLAG_MPSLDFB, 0u);
  EXPECT_EQ(FDK_QmfDomain_ClearPersistentMemory(&domain), QMF_DOMAIN_OK);

  FDK_QmfDomain_FreeMem(&domain);
  EXPECT_EQ(FDK_QmfDomain_IsInitialized(&domain), 0);
  EXPECT_EQ(domain.globalConf.nInputChannels, 0);
  EXPECT_EQ(domain.globalConf.nQmfProcBands_requested, 0);
}

TEST(FDKQmfDomainConfigTest, ClearPersistentMemoryRejectsNullDomain) {
  EXPECT_EQ(FDK_QmfDomain_ClearPersistentMemory(nullptr), QMF_DOMAIN_INIT_ERROR);
}

TEST(FDKQmfDomainSlotTest, SaveOverlapCopiesComplexAndRealOnlyHistory) {
  FDK_QMF_DOMAIN_GC gc = {};
  gc.nQmfOvTimeSlots = 2;
  gc.nQmfTimeSlots = 2;
  gc.nQmfProcBands = kBands;
  FDK_QMF_DOMAIN_IN input = {};
  input.pGlobalConf = &gc;

  std::array<std::array<FIXP_DBL, kBands>, 4> real = {};
  std::array<std::array<FIXP_DBL, kBands>, 4> imag = {};
  std::array<FIXP_DBL*, 4> real_slots = {};
  std::array<FIXP_DBL*, 4> imag_slots = {};
  for (int ts = 0; ts < 4; ++ts) {
    real_slots[ts] = real[ts].data();
    imag_slots[ts] = imag[ts].data();
  }
  input.hQmfSlotsReal = real_slots.data();
  input.hQmfSlotsImag = imag_slots.data();
  real[3][1] = 111;
  imag[3][1] = 222;
  input.scaling.lb_scale = 5;

  FDK_QmfDomain_SaveOverlap(&input, 1);

  EXPECT_EQ(real[1][1], 111);
  EXPECT_EQ(imag[1][1], 222);
  EXPECT_EQ(input.scaling.ov_lb_scale, 5);

  input.hQmfSlotsImag = nullptr;
  real[2][2] = 333;
  FDK_QmfDomain_SaveOverlap(&input, 0);
  EXPECT_EQ(real[0][2], 333);
}

TEST(FDKQmfDomainSlotTest, GetSlotScalesBandsAndClearsUnmappedTail) {
  FDK_QMF_DOMAIN_GC gc = {};
  gc.nQmfOvTimeSlots = 1;
  gc.nQmfTimeSlots = 1;
  gc.nQmfProcBands = kBands;
  FDK_QMF_DOMAIN_IN input = {};
  input.pGlobalConf = &gc;
  input.fb.lsb = 1;
  input.fb.usb = 3;
  input.fb.no_channels = 24;

  std::array<FIXP_DBL, kBands> real_values = {
      static_cast<FIXP_DBL>(0x10000000), static_cast<FIXP_DBL>(0x20000000),
      static_cast<FIXP_DBL>(0x30000000), static_cast<FIXP_DBL>(0x40000000)};
  std::array<FIXP_DBL, kBands> imag_values = {
      static_cast<FIXP_DBL>(0x11000000), static_cast<FIXP_DBL>(0x22000000),
      static_cast<FIXP_DBL>(0x33000000), static_cast<FIXP_DBL>(0x44000000)};
  std::array<FIXP_DBL*, 2> real_slots = {real_values.data(),
                                         real_values.data()};
  std::array<FIXP_DBL*, 2> imag_slots = {imag_values.data(),
                                         imag_values.data()};
  input.hQmfSlotsReal = real_slots.data();
  input.hQmfSlotsImag = imag_slots.data();
  input.scaling.ov_lb_scale = 15;
  input.scaling.lb_scale = 15;
  input.scaling.hb_scale = 15;

  std::array<FIXP_DBL, kBands> out_real = {};
  std::array<FIXP_DBL, kBands> out_imag = {};
  FDK_QmfDomain_GetSlot(&input, 0, 0, kBands, out_real.data(),
                        out_imag.data(), 0);

  EXPECT_NE(out_real[0], static_cast<FIXP_DBL>(0));
  EXPECT_NE(out_imag[2], static_cast<FIXP_DBL>(0));
  EXPECT_EQ(out_real[3], static_cast<FIXP_DBL>(0));
  EXPECT_EQ(out_imag[3], static_cast<FIXP_DBL>(0));

  out_real.fill(7);
  FDK_QmfDomain_GetSlot(&input, 1, 0, kBands, out_real.data(), nullptr, 0);
  EXPECT_EQ(out_real[3], static_cast<FIXP_DBL>(0));
}

TEST(FDKQmfDomainWorkBufferTest, GetWorkBufferReturnsSlotPointers) {
  FDK_QMF_DOMAIN_IN input = {};
  input.workBuf_nBands = kBands;
  input.workBuf_nTimeSlots = kSlots;
  input.workBufferSectSize = kWorkSectionSize;
  std::array<FIXP_DBL, kWorkSectionSize> work = {};
  std::array<FIXP_DBL*, QMF_MAX_WB_SECTIONS> sections = {};
  sections[0] = work.data();
  input.pWorkBuffer = sections.data();

  FIXP_DBL* real = nullptr;
  FIXP_DBL* imag = nullptr;
  FDK_QmfDomain_GetWorkBuffer(&input, 1, &real, &imag);

  EXPECT_EQ(real, work.data() + 8);
  EXPECT_EQ(imag, work.data() + 12);
}

TEST(FDKQmfDomainWorkBufferTest, WorkBuffer2ProcChannelCopiesParkedData) {
  FDK_QMF_DOMAIN_GC gc = {};
  gc.nQmfOvTimeSlots = 0;
  FDK_QMF_DOMAIN_IN input = {};
  input.pGlobalConf = &gc;
  input.workBuf_nBands = kBands;
  input.workBuf_nTimeSlots = kSlots;
  input.workBufferSectSize = kWorkSectionSize;
  std::array<FIXP_DBL, kWorkSectionSize> work = {};
  std::array<FIXP_DBL*, QMF_MAX_WB_SECTIONS> sections = {};
  sections[0] = work.data();
  input.pWorkBuffer = sections.data();
  std::array<std::array<FIXP_DBL, kBands>, kSlots> real = {};
  std::array<std::array<FIXP_DBL, kBands>, kSlots> imag = {};
  std::array<FIXP_DBL*, kSlots> real_slots = {};
  std::array<FIXP_DBL*, kSlots> imag_slots = {};
  for (int ts = 0; ts < kSlots; ++ts) {
    real_slots[ts] = real[ts].data();
    imag_slots[ts] = imag[ts].data();
  }
  input.hQmfSlotsReal = real_slots.data();
  input.hQmfSlotsImag = imag_slots.data();
  work[0] = 101;
  work[4] = 202;
  work[8] = 303;
  work[12] = 404;

  FDK_QmfDomain_WorkBuffer2ProcChannel(&input);

  EXPECT_EQ(real[0][0], 101);
  EXPECT_EQ(imag[0][0], 202);
  EXPECT_EQ(real[1][0], 303);
  EXPECT_EQ(imag[1][0], 404);

  input.hQmfSlotsReal[0] = work.data();
  real[0][0] = 0;
  FDK_QmfDomain_WorkBuffer2ProcChannel(&input);
  EXPECT_EQ(real[0][0], 0);
}

TEST(FDKQmfDomainWorkBufferTest, QmfData2HbeSwapsProcessingAndHbeBuffers) {
  FDK_QMF_DOMAIN_GC gc = {};
  gc.nQmfOvTimeSlots = 0;
  gc.nBandsAnalysis = kBands;
  FDK_QMF_DOMAIN_IN input = {};
  input.pGlobalConf = &gc;
  input.workBuf_nBands = kBands;
  input.workBuf_nTimeSlots = 1;
  input.workBufferSectSize = kWorkSectionSize;
  std::array<FIXP_DBL, kWorkSectionSize> work = {};
  std::array<FIXP_DBL*, QMF_MAX_WB_SECTIONS> sections = {};
  sections[0] = work.data();
  input.pWorkBuffer = sections.data();
  std::array<FIXP_DBL, kBands> real = {1, 2, 3, 4};
  std::array<FIXP_DBL, kBands> imag = {5, 6, 7, 8};
  std::array<FIXP_DBL*, 1> real_slots = {real.data()};
  std::array<FIXP_DBL*, 1> imag_slots = {imag.data()};
  input.hQmfSlotsReal = real_slots.data();
  input.hQmfSlotsImag = imag_slots.data();
  input.hQmfSlotsReal[0] = work.data();
  input.hQmfSlotsImag[0] = work.data() + kBands;
  work[0] = 11;
  work[4] = 55;
  std::array<FIXP_DBL, kBands> hbe_real = {21, 22, 23, 24};
  std::array<FIXP_DBL, kBands> hbe_imag = {31, 32, 33, 34};
  std::array<FIXP_DBL*, 1> hbe_real_slots = {hbe_real.data()};
  std::array<FIXP_DBL*, 1> hbe_imag_slots = {hbe_imag.data()};

  FDK_QmfDomain_QmfData2HBE(&input, hbe_real_slots.data(),
                            hbe_imag_slots.data());

  EXPECT_EQ(work[0], 21);
  EXPECT_EQ(work[4], 31);
  EXPECT_EQ(hbe_real[0], 11);
  EXPECT_EQ(hbe_imag[0], 55);

  std::array<FIXP_DBL, kBands> proc_real = {};
  std::array<FIXP_DBL, kBands> proc_imag = {};
  input.hQmfSlotsReal[0] = proc_real.data();
  input.hQmfSlotsImag[0] = proc_imag.data();
  work[0] = 41;
  work[4] = 51;
  hbe_real[0] = 61;
  hbe_imag[0] = 71;
  FDK_QmfDomain_QmfData2HBE(&input, hbe_real_slots.data(),
                            hbe_imag_slots.data());

  EXPECT_EQ(proc_real[0], 61);
  EXPECT_EQ(proc_imag[0], 71);
  EXPECT_EQ(hbe_real[0], 41);
  EXPECT_EQ(hbe_imag[0], 51);
}

}  // namespace
