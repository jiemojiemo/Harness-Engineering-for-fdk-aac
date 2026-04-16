#include <gtest/gtest.h>

#include <array>

#include "scramble.h"

namespace {

template <size_t N>
void ExpectValuesEqual(const FIXP_DBL (&values)[N],
                       const std::array<FIXP_DBL, N> &expected) {
  for (size_t i = 0; i < N; ++i) {
    EXPECT_EQ(values[i], expected[i]);
  }
}

}  // namespace

TEST(ScrambleTest, SwapsComplexPairsIntoBitReversedOrder) {
  alignas(ALIGNMENT_DEFAULT) FIXP_DBL values[] = {
      10, 11, 20, 21, 30, 31, 40, 41,
  };

  scramble(values, 4);

  ExpectValuesEqual(values, std::array<FIXP_DBL, 8>{
                                10, 11, 30, 31, 20, 21, 40, 41,
                            });
}
