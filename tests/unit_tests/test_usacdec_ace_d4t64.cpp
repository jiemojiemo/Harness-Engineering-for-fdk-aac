#include <gtest/gtest.h>
#include "usacdec_ace_d4t64.h"
#include "common_fix.h"

static constexpr int kSubframeLen = 64;
static constexpr FIXP_COD kPulse =
    (FIXP_COD)(512 << (COD_BITS - FRACT_BITS));

class AcelpDecode4t64Test : public ::testing::Test {
protected:
  FIXP_COD code[kSubframeLen];
  SHORT index[8];

  void SetUp() override {
    FDKmemclear(code, sizeof(code));
    FDKmemclear(index, sizeof(index));
  }

  int CountNonZero() {
    int n = 0;
    for (int i = 0; i < kSubframeLen; ++i) {
      if (code[i] != (FIXP_COD)0) ++n;
    }
    return n;
  }
};

// nbits=12: 2 pulses, index={track_sel0, pulse0, track_sel1, pulse1}
// track = 2*index[0] + k/2
TEST_F(AcelpDecode4t64Test, Nbits12_ZeroIndices) {
  // index = {0,0,0,0}: track0=0, pos=0; track1=1, pos=0
  D_ACELP_decode_4t64(index, 12, code);
  EXPECT_EQ(code[0], kPulse);   // track 0, position 0
  EXPECT_EQ(code[1], kPulse);   // track 1, position 0
  EXPECT_EQ(CountNonZero(), 2);
}

TEST_F(AcelpDecode4t64Test, Nbits12_TrackSelect1) {
  // index = {1, 0, 1, 0}: track0=2*1+0=2, track1=2*1+1=3
  index[0] = 1;
  index[2] = 1;
  D_ACELP_decode_4t64(index, 12, code);
  EXPECT_EQ(code[2], kPulse);   // track 2
  EXPECT_EQ(code[3], kPulse);   // track 3
  EXPECT_EQ(CountNonZero(), 2);
}

TEST_F(AcelpDecode4t64Test, Nbits12_NegativePulse) {
  // pulse index with sign bit (bit 4) set → negative pulse
  index[1] = 16;  // position 0, negative
  D_ACELP_decode_4t64(index, 12, code);
  EXPECT_EQ(code[0], (FIXP_COD)(-kPulse));  // track 0, negative
  EXPECT_EQ(code[1], kPulse);               // track 1, positive
  EXPECT_EQ(CountNonZero(), 2);
}

// nbits=16: 3 pulses (skip one track)
TEST_F(AcelpDecode4t64Test, Nbits16_Offset0_SkipsTrack1) {
  // index[0]=0 → offset=1, skip k=1
  D_ACELP_decode_4t64(index, 16, code);
  EXPECT_EQ(code[0], kPulse);   // track 0
  EXPECT_EQ(code[1], (FIXP_COD)0);  // track 1 skipped
  EXPECT_EQ(code[2], kPulse);   // track 2
  EXPECT_EQ(code[3], kPulse);   // track 3
  EXPECT_EQ(CountNonZero(), 3);
}

TEST_F(AcelpDecode4t64Test, Nbits16_Offset1_SkipsTrack3) {
  // index[0]!=0 → offset=3, skip k=3
  index[0] = 1;
  D_ACELP_decode_4t64(index, 16, code);
  EXPECT_EQ(code[0], kPulse);
  EXPECT_EQ(code[1], kPulse);
  EXPECT_EQ(code[2], kPulse);
  EXPECT_EQ(code[3], (FIXP_COD)0);  // track 3 skipped
  EXPECT_EQ(CountNonZero(), 3);
}

// nbits=20: 4 pulses, one per track (simplest case)
TEST_F(AcelpDecode4t64Test, Nbits20_AllPositive) {
  D_ACELP_decode_4t64(index, 20, code);
  for (int k = 0; k < 4; ++k) {
    EXPECT_EQ(code[k], kPulse) << "track=" << k;
  }
  EXPECT_EQ(CountNonZero(), 4);
}

TEST_F(AcelpDecode4t64Test, Nbits20_MixedSigns) {
  // track 0: position 3, negative (index = 16 + 3 = 19)
  index[0] = 19;
  // track 1: position 0, positive (index = 0)
  // track 2: position 5, positive (index = 5)
  index[2] = 5;
  // track 3: position 10, negative (index = 16 + 10 = 26)
  index[3] = 26;

  D_ACELP_decode_4t64(index, 20, code);

  // track 0 pos 3: code[(3<<2)+0] = code[12] = -512
  EXPECT_EQ(code[12], (FIXP_COD)(-kPulse));
  // track 1 pos 0: code[(0<<2)+1] = code[1] = +512
  EXPECT_EQ(code[1], kPulse);
  // track 2 pos 5: code[(5<<2)+2] = code[22] = +512
  EXPECT_EQ(code[22], kPulse);
  // track 3 pos 10: code[(10<<2)+3] = code[43] = -512
  EXPECT_EQ(code[43], (FIXP_COD)(-kPulse));
  EXPECT_EQ(CountNonZero(), 4);
}

TEST_F(AcelpDecode4t64Test, Nbits20_HighPosition) {
  // position 15 (max), positive
  index[0] = 15;
  D_ACELP_decode_4t64(index, 20, code);
  // code[(15<<2)+0] = code[60]
  EXPECT_EQ(code[60], kPulse);
}

// nbits=28: 2*decode_2p for tracks 0,1 + 2*decode_1p for tracks 2,3
TEST_F(AcelpDecode4t64Test, Nbits28_ZeroIndices) {
  D_ACELP_decode_4t64(index, 28, code);
  // tracks 0,1: 2 pulses each at position 0 → additive
  EXPECT_EQ(code[0], (FIXP_COD)(2 * kPulse));
  EXPECT_EQ(code[1], (FIXP_COD)(2 * kPulse));
  // tracks 2,3: 1 pulse each
  EXPECT_EQ(code[2], kPulse);
  EXPECT_EQ(code[3], kPulse);
  EXPECT_EQ(CountNonZero(), 4);
}

// nbits=36: 4*decode_2p → 8 pulses
TEST_F(AcelpDecode4t64Test, Nbits36_ZeroIndices) {
  D_ACELP_decode_4t64(index, 36, code);
  for (int k = 0; k < 4; ++k) {
    EXPECT_EQ(code[k], (FIXP_COD)(2 * kPulse)) << "track=" << k;
  }
  EXPECT_EQ(CountNonZero(), 4);
}

// nbits=44: 2*decode_3p for tracks 0,1 + 2*decode_2p for tracks 2,3
TEST_F(AcelpDecode4t64Test, Nbits44_ZeroIndices) {
  D_ACELP_decode_4t64(index, 44, code);
  EXPECT_EQ(code[0], (FIXP_COD)(3 * kPulse));
  EXPECT_EQ(code[1], (FIXP_COD)(3 * kPulse));
  EXPECT_EQ(code[2], (FIXP_COD)(2 * kPulse));
  EXPECT_EQ(code[3], (FIXP_COD)(2 * kPulse));
  EXPECT_EQ(CountNonZero(), 4);
}

// nbits=52: 4*decode_3p → 12 pulses
TEST_F(AcelpDecode4t64Test, Nbits52_ZeroIndices) {
  D_ACELP_decode_4t64(index, 52, code);
  for (int k = 0; k < 4; ++k) {
    EXPECT_EQ(code[k], (FIXP_COD)(3 * kPulse)) << "track=" << k;
  }
  EXPECT_EQ(CountNonZero(), 4);
}

// nbits=64: decode_4p_4N → 16 pulses
TEST_F(AcelpDecode4t64Test, Nbits64_ZeroIndices) {
  D_ACELP_decode_4t64(index, 64, code);
  for (int k = 0; k < 4; ++k) {
    EXPECT_EQ(code[k], (FIXP_COD)(4 * kPulse)) << "track=" << k;
  }
  EXPECT_EQ(CountNonZero(), 4);
}

// nbits=64 with non-zero indices to exercise decode_4p_4N switch cases
TEST_F(AcelpDecode4t64Test, Nbits64_SwitchCase1) {
  // Top 2 bits = 01 in decode_4p_4N → case 1
  // L_index = (index[k] << 14) + index[k+4]
  // For case 1: bits [14..15] = 01 → index[0] must have bit 0 set
  // index[0] = 1 (bits 14-15 of L_index = 01 after <<14)
  index[0] = 1;  // top word
  index[4] = 0;  // bottom word
  // tracks 1-3 stay zero (case 0)
  D_ACELP_decode_4t64(index, 64, code);
  // Track 0 case 1: 1 pulse at offset + 3 at offset+8 → spreads across positions
  // Tracks 1-3 still at position 0; track 0 has pulses at different positions
  EXPECT_GT(CountNonZero(), 0);
  // Verify tracks 1-3 still get 4 pulses each at position 0
  EXPECT_EQ(code[1], (FIXP_COD)(4 * kPulse));
  EXPECT_EQ(code[2], (FIXP_COD)(4 * kPulse));
  EXPECT_EQ(code[3], (FIXP_COD)(4 * kPulse));
}

TEST_F(AcelpDecode4t64Test, Nbits64_SwitchCase2) {
  // Top 2 bits = 10 → case 2: 2+2 split
  index[0] = 2;
  index[4] = 0;
  D_ACELP_decode_4t64(index, 64, code);
  EXPECT_GT(CountNonZero(), 0);
  EXPECT_EQ(code[1], (FIXP_COD)(4 * kPulse));
  EXPECT_EQ(code[2], (FIXP_COD)(4 * kPulse));
  EXPECT_EQ(code[3], (FIXP_COD)(4 * kPulse));
}

TEST_F(AcelpDecode4t64Test, Nbits64_SwitchCase3) {
  // Top 2 bits = 11 → case 3: 3+1 split
  index[0] = 3;
  index[4] = 0;
  D_ACELP_decode_4t64(index, 64, code);
  EXPECT_GT(CountNonZero(), 0);
  EXPECT_EQ(code[1], (FIXP_COD)(4 * kPulse));
  EXPECT_EQ(code[2], (FIXP_COD)(4 * kPulse));
  EXPECT_EQ(code[3], (FIXP_COD)(4 * kPulse));
}

// Test decode_4p_4N case 0 with sub-bit set → D_ACELP_decode_4p_4N1 offset branch
TEST_F(AcelpDecode4t64Test, Nbits64_Case0_SubBitSet) {
  // case 0, bit (4*n_1+1) = bit 13 set → j = offset + (1<<n_1)
  // index[0] << 14: bit 13 of L_index corresponds to bit 13 in lower word
  index[0] = 0;
  index[4] = (1 << 13);  // bit 13 set
  D_ACELP_decode_4t64(index, 64, code);
  // All 4 pulses now go to positions in the upper half (offset=8)
  EXPECT_EQ(CountNonZero(), 4);
}

// Verify that decode_2p_2N1 handles pos2 < pos1 correctly
TEST_F(AcelpDecode4t64Test, Nbits36_Decode2p_PosOrder) {
  // decode_2p_2N1(index, 4, 0, pos):
  // pos1 = (index >> 4) & 15, pos2 = index & 15
  // If pos2 < pos1 and sign bit set → pos1 += 16
  // If pos2 < pos1 and sign bit clear → pos2 += 16
  // index = (sign << 8) | (pos1 << 4) | pos2
  // pos1=5, pos2=3 (pos2 < pos1), sign=0 → pos2 += 16 → negative
  index[0] = (5 << 4) | 3;  // = 83
  D_ACELP_decode_4t64(index, 36, code);
  // track 0: pos1=5, pos2=3+16=19
  // code[(5<<2)+0] = code[20] = +512
  // code[(3<<2)+0] = code[12], pos=19, (19&16)!=0 → -512
  EXPECT_EQ(code[20], kPulse);
  EXPECT_EQ(code[12], (FIXP_COD)(-kPulse));
}

TEST_F(AcelpDecode4t64Test, Nbits36_Decode2p_BothNegative) {
  // pos2 >= pos1, sign=1 → both pos1 += 16, pos2 += 16
  // pos1=3, pos2=5, sign=1
  index[0] = (1 << 8) | (3 << 4) | 5;  // = 309
  D_ACELP_decode_4t64(index, 36, code);
  // pos1=3+16=19, pos2=5+16=21
  // code[(3<<2)+0] = code[12], (19&16)!=0 → -512
  // code[(5<<2)+0] = code[20], (21&16)!=0 → -512
  EXPECT_EQ(code[12], (FIXP_COD)(-kPulse));
  EXPECT_EQ(code[20], (FIXP_COD)(-kPulse));
}

// Verify code vector is zeroed at the start
TEST_F(AcelpDecode4t64Test, Nbits20_ClearsCodeFirst) {
  // Pre-fill code with garbage
  for (int i = 0; i < kSubframeLen; ++i) code[i] = (FIXP_COD)9999;
  D_ACELP_decode_4t64(index, 20, code);
  // Non-pulse positions must be zero
  EXPECT_EQ(code[4], (FIXP_COD)0);
  EXPECT_EQ(code[10], (FIXP_COD)0);
  EXPECT_EQ(code[63], (FIXP_COD)0);
}
