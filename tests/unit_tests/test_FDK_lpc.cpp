#include <gtest/gtest.h>
#include "FDK_lpc.h"

class LpcTest : public ::testing::Test {
protected:
  static constexpr int kOrder = 4;
  static constexpr int kSignalSize = 8;

  FIXP_DBL signal[kSignalSize];
  FIXP_DBL state[LPC_MAX_ORDER];
  int stateIndex;

  void SetUp() override {
    FDKmemclear(signal, sizeof(signal));
    FDKmemclear(state, sizeof(state));
    stateIndex = 0;
  }
};

// --- CLpc_SynthesisLattice (SGL coeff) ---

TEST_F(LpcTest, SynthesisLatticeSgl_IncForward_ZeroCoeffs) {
  FIXP_SGL coeff[kOrder] = {0, 0, 0, 0};
  signal[0] = (FIXP_DBL)0x1000;
  signal[1] = (FIXP_DBL)0x2000;

  CLpc_SynthesisLattice(signal, kSignalSize, 0, 0, 1, coeff, kOrder, state);

  // With zero coefficients, output = input (scaled)
  EXPECT_NE(signal[0], (FIXP_DBL)0);
}

TEST_F(LpcTest, SynthesisLatticeSgl_IncBackward) {
  FIXP_SGL coeff[kOrder] = {0, 0, 0, 0};
  signal[kSignalSize - 1] = (FIXP_DBL)0x1000;

  CLpc_SynthesisLattice(signal, kSignalSize, 0, 0, -1, coeff, kOrder, state);

  EXPECT_NE(signal[kSignalSize - 1], (FIXP_DBL)0);
}

TEST_F(LpcTest, SynthesisLatticeSgl_NonZeroCoeffs) {
  FIXP_SGL coeff[kOrder];
  for (int i = 0; i < kOrder; ++i)
    coeff[i] = (FIXP_SGL)(0x100 * (i + 1));
  for (int i = 0; i < kSignalSize; ++i)
    signal[i] = (FIXP_DBL)(0x10000 * (i + 1));

  CLpc_SynthesisLattice(signal, kSignalSize, 0, 0, 1, coeff, kOrder, state);

  // State must be updated
  EXPECT_NE(state[0], (FIXP_DBL)0);
}

// --- CLpc_SynthesisLattice (DBL coeff) ---

TEST_F(LpcTest, SynthesisLatticeDBL_IncForward_ZeroCoeffs) {
  FIXP_DBL coeff[kOrder] = {0, 0, 0, 0};
  signal[0] = (FIXP_DBL)0x1000;
  signal[1] = (FIXP_DBL)0x2000;

  CLpc_SynthesisLattice(signal, kSignalSize, 0, 0, 1, coeff, kOrder, state);

  EXPECT_NE(signal[0], (FIXP_DBL)0);
}

TEST_F(LpcTest, SynthesisLatticeDBL_IncBackward) {
  FIXP_DBL coeff[kOrder] = {0, 0, 0, 0};
  signal[kSignalSize - 1] = (FIXP_DBL)0x1000;

  CLpc_SynthesisLattice(signal, kSignalSize, 0, 0, -1, coeff, kOrder, state);

  EXPECT_NE(signal[kSignalSize - 1], (FIXP_DBL)0);
}

TEST_F(LpcTest, SynthesisLatticeDBL_NonZeroCoeffs) {
  FIXP_DBL coeff[kOrder];
  for (int i = 0; i < kOrder; ++i)
    coeff[i] = (FIXP_DBL)(0x1000 * (i + 1));
  for (int i = 0; i < kSignalSize; ++i)
    signal[i] = (FIXP_DBL)(0x10000 * (i + 1));

  CLpc_SynthesisLattice(signal, kSignalSize, 0, 0, 1, coeff, kOrder, state);

  EXPECT_NE(state[0], (FIXP_DBL)0);
}

// --- CLpc_Synthesis (FIXP_LPC_TNS) ---

TEST_F(LpcTest, SynthesisTNS_IncForward) {
  FIXP_LPC_TNS coeff[kOrder] = {0, 0, 0, 0};
  signal[0] = (FIXP_DBL)0x10000;

  CLpc_Synthesis(signal, kSignalSize, 0, 1, coeff, 0, kOrder, state,
                 &stateIndex);

  EXPECT_NE(signal[0], (FIXP_DBL)0);
}

TEST_F(LpcTest, SynthesisTNS_IncBackward) {
  FIXP_LPC_TNS coeff[kOrder] = {0, 0, 0, 0};
  signal[kSignalSize - 1] = (FIXP_DBL)0x10000;

  CLpc_Synthesis(signal, kSignalSize, 0, -1, coeff, 0, kOrder, state,
                 &stateIndex);

  EXPECT_NE(signal[kSignalSize - 1], (FIXP_DBL)0);
}

TEST_F(LpcTest, SynthesisTNS_StateIndexWrap) {
  FIXP_LPC_TNS coeff[kOrder] = {0, 0, 0, 0};
  stateIndex = 0;  // will wrap to order-1

  CLpc_Synthesis(signal, 1, 0, 1, coeff, 0, kOrder, state, &stateIndex);

  EXPECT_EQ(stateIndex, kOrder - 1);
}

TEST_F(LpcTest, SynthesisTNS_StateIndexNoWrap) {
  FIXP_LPC_TNS coeff[kOrder] = {0, 0, 0, 0};
  stateIndex = 2;

  CLpc_Synthesis(signal, 1, 0, 1, coeff, 0, kOrder, state, &stateIndex);

  EXPECT_EQ(stateIndex, 1);
}

// --- CLpc_Synthesis (FIXP_LPC / default) ---

TEST_F(LpcTest, SynthesisLPC_IncForward) {
  FIXP_LPC coeff[kOrder] = {0, 0, 0, 0};
  signal[0] = (FIXP_DBL)0x10000;

  CLpc_Synthesis(signal, kSignalSize, 0, 1, coeff, 0, kOrder, state,
                 &stateIndex);

  EXPECT_NE(signal[0], (FIXP_DBL)0);
}

TEST_F(LpcTest, SynthesisLPC_IncBackward) {
  FIXP_LPC coeff[kOrder] = {0, 0, 0, 0};
  signal[kSignalSize - 1] = (FIXP_DBL)0x10000;

  CLpc_Synthesis(signal, kSignalSize, 0, -1, coeff, 0, kOrder, state,
                 &stateIndex);

  EXPECT_NE(signal[kSignalSize - 1], (FIXP_DBL)0);
}

TEST_F(LpcTest, SynthesisLPC_StateIndexWrap) {
  FIXP_LPC coeff[kOrder] = {0, 0, 0, 0};
  stateIndex = 0;

  CLpc_Synthesis(signal, 1, 0, 1, coeff, 0, kOrder, state, &stateIndex);

  EXPECT_EQ(stateIndex, kOrder - 1);
}

TEST_F(LpcTest, SynthesisLPC_StateIndexNoWrap) {
  FIXP_LPC coeff[kOrder] = {0, 0, 0, 0};
  stateIndex = 2;

  CLpc_Synthesis(signal, 1, 0, 1, coeff, 0, kOrder, state, &stateIndex);

  EXPECT_EQ(stateIndex, 1);
}

// --- CLpc_Analysis ---

TEST_F(LpcTest, Analysis_OrderZero_Noop) {
  signal[0] = (FIXP_DBL)0x10000;
  FIXP_DBL saved = signal[0];

  CLpc_Analysis(signal, kSignalSize, nullptr, 0, 0, state, &stateIndex);

  EXPECT_EQ(signal[0], saved);
}

TEST_F(LpcTest, Analysis_NullFilterStateIndex) {
  FIXP_LPC coeff[kOrder] = {0, 0, 0, 0};
  signal[0] = (FIXP_DBL)0x10000;

  CLpc_Analysis(signal, kSignalSize, coeff, 0, kOrder, state, nullptr);

  // Should run without crash, stateIndex not updated externally
}

TEST_F(LpcTest, Analysis_WithFilterStateIndex) {
  FIXP_LPC coeff[kOrder] = {0, 0, 0, 0};
  signal[0] = (FIXP_DBL)0x10000;
  stateIndex = 0;

  // 3 samples: stateIndex goes 0→3→2→1
  CLpc_Analysis(signal, 3, coeff, 0, kOrder, state, &stateIndex);

  EXPECT_EQ(stateIndex, 1);
}

TEST_F(LpcTest, Analysis_StateIndexWraps) {
  FIXP_LPC coeff[kOrder] = {0, 0, 0, 0};
  for (int i = 0; i < kSignalSize; ++i)
    signal[i] = (FIXP_DBL)(0x100 * (i + 1));
  stateIndex = 0;

  CLpc_Analysis(signal, kSignalSize, coeff, 0, kOrder, state, &stateIndex);

  // After 8 iterations with order 4, stateIndex wraps multiple times
  EXPECT_GE(stateIndex, 0);
  EXPECT_LT(stateIndex, 4);
}

TEST_F(LpcTest, Analysis_NonZeroCoeffs) {
  FIXP_LPC coeff[kOrder];
  for (int i = 0; i < kOrder; ++i)
    coeff[i] = (FIXP_LPC)(0x100 * (i + 1));
  for (int i = 0; i < kSignalSize; ++i)
    signal[i] = (FIXP_DBL)(0x10000 * (i + 1));
  stateIndex = 0;

  CLpc_Analysis(signal, kSignalSize, coeff, 0, kOrder, state, &stateIndex);

  EXPECT_NE(state[0], (FIXP_DBL)0);
}

// --- CLpc_ParcorToLpc (FIXP_LPC_TNS) ---

TEST_F(LpcTest, ParcorToLpcTNS_EvenOrder) {
  FIXP_LPC_TNS reflCoeff[4] = {(FIXP_DBL)0x10000000, (FIXP_DBL)0x08000000,
                                (FIXP_DBL)0x04000000, (FIXP_DBL)0x02000000};
  FIXP_LPC_TNS lpcCoeff[4];
  FIXP_DBL workBuffer[4];

  INT e = CLpc_ParcorToLpc(reflCoeff, lpcCoeff, 4, workBuffer);

  EXPECT_GE(e, 0);
  EXPECT_LE(e, 6);
  EXPECT_NE(lpcCoeff[0], (FIXP_LPC_TNS)0);
}

TEST_F(LpcTest, ParcorToLpcTNS_OddOrder) {
  FIXP_LPC_TNS reflCoeff[3] = {(FIXP_DBL)0x10000000, (FIXP_DBL)0x08000000,
                                (FIXP_DBL)0x04000000};
  FIXP_LPC_TNS lpcCoeff[3];
  FIXP_DBL workBuffer[3];

  INT e = CLpc_ParcorToLpc(reflCoeff, lpcCoeff, 3, workBuffer);

  EXPECT_GE(e, 0);
  EXPECT_LE(e, 6);
}

TEST_F(LpcTest, ParcorToLpcTNS_SingleCoeff) {
  FIXP_LPC_TNS reflCoeff[1] = {(FIXP_DBL)0x20000000};
  FIXP_LPC_TNS lpcCoeff[1];
  FIXP_DBL workBuffer[1];

  INT e = CLpc_ParcorToLpc(reflCoeff, lpcCoeff, 1, workBuffer);

  EXPECT_GE(e, 0);
}

// --- CLpc_ParcorToLpc (FIXP_LPC / default) ---

TEST_F(LpcTest, ParcorToLpcDefault_EvenOrder) {
  FIXP_LPC reflCoeff[4] = {(FIXP_SGL)0x1000, (FIXP_SGL)0x0800,
                            (FIXP_SGL)0x0400, (FIXP_SGL)0x0200};
  FIXP_LPC lpcCoeff[4];
  FIXP_DBL workBuffer[4];

  INT e = CLpc_ParcorToLpc(reflCoeff, lpcCoeff, 4, workBuffer);

  EXPECT_GE(e, 0);
  EXPECT_LE(e, 6);
  EXPECT_NE(lpcCoeff[0], (FIXP_LPC)0);
}

TEST_F(LpcTest, ParcorToLpcDefault_OddOrder) {
  FIXP_LPC reflCoeff[3] = {(FIXP_SGL)0x1000, (FIXP_SGL)0x0800,
                            (FIXP_SGL)0x0400};
  FIXP_LPC lpcCoeff[3];
  FIXP_DBL workBuffer[3];

  INT e = CLpc_ParcorToLpc(reflCoeff, lpcCoeff, 3, workBuffer);

  EXPECT_GE(e, 0);
  EXPECT_LE(e, 6);
}

// --- CLpc_AutoToParcor ---

TEST_F(LpcTest, AutoToParcor_ZeroAutoCorr) {
  FIXP_DBL acorr[kOrder + 1] = {0, 0, 0, 0, 0};
  FIXP_LPC reflCoeff[kOrder];
  FIXP_DBL predGain_m;
  INT predGain_e;

  CLpc_AutoToParcor(acorr, 0, reflCoeff, kOrder, &predGain_m, &predGain_e);

  EXPECT_EQ(predGain_m, FL2FXCONST_DBL(0.5f));
  EXPECT_EQ(predGain_e, 1);
  for (int i = 0; i < kOrder; ++i) {
    EXPECT_EQ(reflCoeff[i], (FIXP_LPC)0);
  }
}

TEST_F(LpcTest, AutoToParcor_ZeroAutoCorrWithoutPredictionGain) {
  FIXP_DBL acorr[kOrder + 1] = {0, 0, 0, 0, 0};
  FIXP_LPC reflCoeff[kOrder];

  CLpc_AutoToParcor(acorr, 0, reflCoeff, kOrder, nullptr, nullptr);

  for (int i = 0; i < kOrder; ++i) {
    EXPECT_EQ(reflCoeff[i], (FIXP_LPC)0);
  }
}

TEST_F(LpcTest, AutoToParcor_NullPredictionGain) {
  FIXP_DBL acorr[kOrder + 1] = {(FIXP_DBL)0x40000000, (FIXP_DBL)0x20000000,
                                  (FIXP_DBL)0x10000000, (FIXP_DBL)0x08000000,
                                  (FIXP_DBL)0x04000000};
  FIXP_LPC reflCoeff[kOrder];

  CLpc_AutoToParcor(acorr, 0, reflCoeff, kOrder, nullptr, nullptr);

  // Should not crash; reflCoeff should have values
  EXPECT_NE(reflCoeff[0], (FIXP_LPC)0);
}

TEST_F(LpcTest, AutoToParcor_NormalCase) {
  FIXP_DBL acorr[kOrder + 1] = {(FIXP_DBL)0x40000000, (FIXP_DBL)0x20000000,
                                  (FIXP_DBL)0x10000000, (FIXP_DBL)0x08000000,
                                  (FIXP_DBL)0x04000000};
  FIXP_LPC reflCoeff[kOrder];
  FIXP_DBL predGain_m;
  INT predGain_e;

  CLpc_AutoToParcor(acorr, 0, reflCoeff, kOrder, &predGain_m, &predGain_e);

  EXPECT_NE(reflCoeff[0], (FIXP_LPC)0);
  EXPECT_NE(predGain_m, (FIXP_DBL)0);
}

TEST_F(LpcTest, AutoToParcor_AcorrBreakCondition) {
  // acorr[0] < tmp triggers early break
  // Set acorr[1] > acorr[0] so workBuffer[0] > acorr[0] after sign flip
  FIXP_DBL acorr[kOrder + 1] = {(FIXP_DBL)0x10000000, (FIXP_DBL)0x20000000,
                                  0, 0, 0};
  FIXP_LPC reflCoeff[kOrder];
  FIXP_DBL predGain_m;
  INT predGain_e;

  CLpc_AutoToParcor(acorr, 0, reflCoeff, kOrder, &predGain_m, &predGain_e);

  // Should complete without crash; first reflCoeff may be 0 due to early break
  EXPECT_NE(predGain_m, (FIXP_DBL)0);
}

TEST_F(LpcTest, AutoToParcor_PredGainNonPositiveDenum) {
  FIXP_DBL acorr[2] = {(FIXP_DBL)0x1000, (FIXP_DBL)0x1000};
  FIXP_LPC reflCoeff[1];
  FIXP_DBL predGain_m;
  INT predGain_e;

  CLpc_AutoToParcor(acorr, 0, reflCoeff, 1, &predGain_m, &predGain_e);

  EXPECT_EQ(acorr[0], (FIXP_DBL)0);
  EXPECT_EQ(reflCoeff[0], static_cast<FIXP_LPC>(-32768));
  EXPECT_EQ(predGain_m, (FIXP_DBL)0);
  EXPECT_EQ(predGain_e, 0);
}
