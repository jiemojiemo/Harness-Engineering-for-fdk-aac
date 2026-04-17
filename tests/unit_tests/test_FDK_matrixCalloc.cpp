#include <cstdint>
#include <gtest/gtest.h>

#include "FDK_matrixCalloc.h"

namespace {

TEST(FDKMatrixCalloc1DTest, AllocatesZeroInitializedBuffersAcrossVariants) {
  auto* plain = static_cast<UINT*>(fdkCallocMatrix1D(4, sizeof(UINT)));
  auto* aligned = static_cast<UINT*>(fdkCallocMatrix1D_aligned(4, sizeof(UINT)));
  auto* internal =
      static_cast<UINT*>(fdkCallocMatrix1D_int(4, sizeof(UINT), SECT_DATA_L1));
  auto* internalAligned = static_cast<UINT*>(
      fdkCallocMatrix1D_int_aligned(4, sizeof(UINT), SECT_DATA_L1));

  ASSERT_NE(plain, nullptr);
  ASSERT_NE(aligned, nullptr);
  ASSERT_NE(internal, nullptr);
  ASSERT_NE(internalAligned, nullptr);

  for (UINT i = 0; i < 4; ++i) {
    EXPECT_EQ(plain[i], 0U);
    EXPECT_EQ(aligned[i], 0U);
    EXPECT_EQ(internal[i], 0U);
    EXPECT_EQ(internalAligned[i], 0U);
  }

  EXPECT_EQ(reinterpret_cast<std::uintptr_t>(aligned) % ALIGNMENT_DEFAULT, 0U);
  EXPECT_EQ(reinterpret_cast<std::uintptr_t>(internalAligned) % ALIGNMENT_DEFAULT,
            0U);

  fdkFreeMatrix1D(plain);
  fdkFreeMatrix1D_aligned(aligned);
  fdkFreeMatrix1D(internal);
  fdkFreeMatrix1D_aligned(internalAligned);
}

TEST(FDKMatrixFree1DTest, IgnoresNullPointersForBothFreeFunctions) {
  fdkFreeMatrix1D(nullptr);
  fdkFreeMatrix1D_aligned(nullptr);
}

TEST(FDKMatrixCalloc2DTest, ReturnsNullWhenAnyDimensionIsZero) {
  EXPECT_EQ(fdkCallocMatrix2D(0, 3, sizeof(UINT)), nullptr);
  EXPECT_EQ(fdkCallocMatrix2D(2, 0, sizeof(UINT)), nullptr);
  EXPECT_EQ(fdkCallocMatrix2D_aligned(0, 3, sizeof(UINT)), nullptr);
  EXPECT_EQ(fdkCallocMatrix2D_aligned(2, 0, sizeof(UINT)), nullptr);
  EXPECT_EQ(fdkCallocMatrix2D_int(0, 3, sizeof(UINT), SECT_DATA_L1), nullptr);
  EXPECT_EQ(fdkCallocMatrix2D_int(2, 0, sizeof(UINT), SECT_DATA_L1), nullptr);
  EXPECT_EQ(fdkCallocMatrix2D_int_aligned(0, 3, sizeof(UINT), SECT_DATA_L1),
            nullptr);
  EXPECT_EQ(fdkCallocMatrix2D_int_aligned(2, 0, sizeof(UINT), SECT_DATA_L1),
            nullptr);
}

TEST(FDKMatrixCalloc2DTest, BuildsContiguousZeroInitializedRowsAcrossVariants) {
  auto* plain = reinterpret_cast<UINT**>(fdkCallocMatrix2D(2, 3, sizeof(UINT)));
  auto* aligned = reinterpret_cast<UINT**>(
      fdkCallocMatrix2D_aligned(2, 3, sizeof(UINT)));
  auto* internal = reinterpret_cast<UINT**>(
      fdkCallocMatrix2D_int(2, 3, sizeof(UINT), SECT_DATA_L1));
  auto* internalAligned = reinterpret_cast<UINT**>(
      fdkCallocMatrix2D_int_aligned(2, 3, sizeof(UINT), SECT_DATA_L1));

  ASSERT_NE(plain, nullptr);
  ASSERT_NE(aligned, nullptr);
  ASSERT_NE(internal, nullptr);
  ASSERT_NE(internalAligned, nullptr);

  EXPECT_EQ(plain[1], plain[0] + 3);
  EXPECT_EQ(aligned[1], aligned[0] + 3);
  EXPECT_EQ(internal[1], internal[0] + 3);
  EXPECT_EQ(internalAligned[1], internalAligned[0] + 3);
  EXPECT_EQ(reinterpret_cast<std::uintptr_t>(aligned[0]) % ALIGNMENT_DEFAULT,
            0U);
  EXPECT_EQ(
      reinterpret_cast<std::uintptr_t>(internalAligned[0]) % ALIGNMENT_DEFAULT,
      0U);

  for (UINT row = 0; row < 2; ++row) {
    for (UINT col = 0; col < 3; ++col) {
      EXPECT_EQ(plain[row][col], 0U);
      EXPECT_EQ(aligned[row][col], 0U);
      EXPECT_EQ(internal[row][col], 0U);
      EXPECT_EQ(internalAligned[row][col], 0U);
    }
  }

  plain[1][2] = 7;
  aligned[1][2] = 8;
  internal[1][2] = 9;
  internalAligned[1][2] = 10;

  EXPECT_EQ(plain[1][2], 7U);
  EXPECT_EQ(aligned[1][2], 8U);
  EXPECT_EQ(internal[1][2], 9U);
  EXPECT_EQ(internalAligned[1][2], 10U);

  fdkFreeMatrix2D(reinterpret_cast<void**>(plain));
  fdkFreeMatrix2D_aligned(reinterpret_cast<void**>(aligned));
  fdkFreeMatrix2D(reinterpret_cast<void**>(internal));
  fdkFreeMatrix2D_aligned(reinterpret_cast<void**>(internalAligned));
}

TEST(FDKMatrixFree2DTest, IgnoresNullPointersForBothFreeFunctions) {
  fdkFreeMatrix2D(nullptr);
  fdkFreeMatrix2D_aligned(nullptr);
}

TEST(FDKMatrixCalloc3DTest, ReturnsNullWhenAnyDimensionIsZero) {
  EXPECT_EQ(fdkCallocMatrix3D(0, 2, 3, sizeof(UINT)), nullptr);
  EXPECT_EQ(fdkCallocMatrix3D(1, 0, 3, sizeof(UINT)), nullptr);
  EXPECT_EQ(fdkCallocMatrix3D(1, 2, 0, sizeof(UINT)), nullptr);
  EXPECT_EQ(fdkCallocMatrix3D_int(0, 2, 3, sizeof(UINT), SECT_DATA_L1),
            nullptr);
  EXPECT_EQ(fdkCallocMatrix3D_int(1, 0, 3, sizeof(UINT), SECT_DATA_L1),
            nullptr);
  EXPECT_EQ(fdkCallocMatrix3D_int(1, 2, 0, sizeof(UINT), SECT_DATA_L1),
            nullptr);
}

TEST(FDKMatrixCalloc3DTest, BuildsContiguousLayersAcrossVariants) {
  auto* plain =
      reinterpret_cast<UINT***>(fdkCallocMatrix3D(2, 2, 3, sizeof(UINT)));
  auto* internal = reinterpret_cast<UINT***>(
      fdkCallocMatrix3D_int(2, 2, 3, sizeof(UINT), SECT_DATA_L1));

  ASSERT_NE(plain, nullptr);
  ASSERT_NE(internal, nullptr);

  EXPECT_EQ(plain[1], plain[0] + 2);
  EXPECT_EQ(plain[0][1], plain[0][0] + 3);
  EXPECT_EQ(plain[1][0], plain[0][0] + 6);
  EXPECT_EQ(internal[1], internal[0] + 2);
  EXPECT_EQ(internal[0][1], internal[0][0] + 3);
  EXPECT_EQ(internal[1][0], internal[0][0] + 6);

  for (UINT i = 0; i < 2; ++i) {
    for (UINT j = 0; j < 2; ++j) {
      for (UINT k = 0; k < 3; ++k) {
        EXPECT_EQ(plain[i][j][k], 0U);
        EXPECT_EQ(internal[i][j][k], 0U);
      }
    }
  }

  plain[1][1][2] = 11;
  internal[1][1][2] = 12;

  EXPECT_EQ(plain[1][1][2], 11U);
  EXPECT_EQ(internal[1][1][2], 12U);

  fdkFreeMatrix3D(reinterpret_cast<void***>(plain));
  fdkFreeMatrix3D(reinterpret_cast<void***>(internal));
}

TEST(FDKMatrixFree3DTest, HandlesNullOuterAndInnerPointers) {
  auto* topLevel = static_cast<void***>(fdkCallocMatrix1D(1, sizeof(void**)));
  ASSERT_NE(topLevel, nullptr);
  EXPECT_EQ(topLevel[0], nullptr);

  fdkFreeMatrix3D(nullptr);
  fdkFreeMatrix3D(topLevel);
}

}  // namespace
