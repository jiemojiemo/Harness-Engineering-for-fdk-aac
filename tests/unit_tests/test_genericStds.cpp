#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

#include <gtest/gtest.h>

#include "genericStds.h"

UINT FDKtoLittleEndianWithFlag(UINT val, int isLittleEndian);
UINT FDKfwrite_EL_withEndianness(const void* ptrf, INT size, UINT nmemb, FDKFILE* fp,
                                 int isLittleEndian);
void FDKfread_EL_applyEndianness(void* dst, INT size, UINT nmemb, int isLittleEndian);

namespace {

std::string MakeTempPath(const char* suffix) {
  std::string result = testing::TempDir();
  if (!result.empty() && result.back() != '/') {
    result += '/';
  }
  result += "fdk-aac-genericStds-";
  result += ::testing::UnitTest::GetInstance()->current_test_info()->name();
  result += "-";
  result += suffix;
  return result;
}

class TempFilePath {
 public:
  explicit TempFilePath(const char* suffix) : path_(MakeTempPath(suffix)) {}

  ~TempFilePath() { std::remove(path_.c_str()); }

  const char* c_str() const { return path_.c_str(); }

 private:
  std::string path_;
};

template <typename Container>
void WriteTempFile(const TempFilePath& path, const Container& bytes) {
  FDKFILE* writer = FDKfopen(path.c_str(), "wb");
  ASSERT_NE(writer, nullptr);
  EXPECT_EQ(FDKfwrite(bytes.data(), 1, bytes.size(), writer), bytes.size());
  EXPECT_EQ(FDKfclose(writer), 0);
}

}  // namespace

TEST(GenericStdsTest, AlignedAllocatorsRespectRequestedAlignment) {
  void* aligned = FDKaalloc(32, 16);
  void* alignedL = FDKaalloc_L(32, 16, SECT_DATA_L1);

  ASSERT_NE(aligned, nullptr);
  ASSERT_NE(alignedL, nullptr);
  EXPECT_EQ(reinterpret_cast<uintptr_t>(aligned) % 16u, 0u);
  EXPECT_EQ(reinterpret_cast<uintptr_t>(alignedL) % 16u, 0u);

  FDKafree(aligned);
  FDKafree_L(alignedL);
}

TEST(GenericStdsTest, AlignedAllocatorsUseDefaultAlignmentWhenZeroIsRequested) {
  void* aligned = FDKaalloc(32, 0);
  void* alignedL = FDKaalloc_L(32, 0, SECT_DATA_L1);

  ASSERT_NE(aligned, nullptr);
  ASSERT_NE(alignedL, nullptr);
  EXPECT_EQ(reinterpret_cast<uintptr_t>(aligned) % ALIGNMENT_DEFAULT, 0u);
  EXPECT_EQ(reinterpret_cast<uintptr_t>(alignedL) % ALIGNMENT_DEFAULT, 0u);

  FDKafree(aligned);
  FDKafree_L(alignedL);
}

TEST(GenericStdsTest, CallocInitializesAllocatedBytesToZero) {
  auto* values = static_cast<unsigned char*>(FDKcalloc(4, sizeof(unsigned char)));

  ASSERT_NE(values, nullptr);
  EXPECT_EQ(values[0], 0u);
  EXPECT_EQ(values[1], 0u);
  EXPECT_EQ(values[2], 0u);
  EXPECT_EQ(values[3], 0u);

  FDKfree(values);
}

TEST(GenericStdsTest, MallocReturnsWritableStorage) {
  auto* values = static_cast<unsigned char*>(FDKmalloc(4));

  ASSERT_NE(values, nullptr);
  values[0] = 1;
  values[1] = 2;
  values[2] = 3;
  values[3] = 4;

  EXPECT_EQ(values[0], 1u);
  EXPECT_EQ(values[1], 2u);
  EXPECT_EQ(values[2], 3u);
  EXPECT_EQ(values[3], 4u);

  FDKfree(values);
}

TEST(GenericStdsTest, StrcpyCopiesCStringIncludingTerminator) {
  std::array<char, 8> buffer = {};

  FDKstrcpy(buffer.data(), "abcd");

  EXPECT_EQ(FDKstrlen(buffer.data()), 4u);
  EXPECT_EQ(FDKstrcmp(buffer.data(), "abcd"), 0);
}

TEST(GenericStdsTest, StrncpyLimitsCopiedBytesToRequestedCount) {
  std::array<char, 8> buffer = {'x', 'x', 'x', 'x', 'x', 'x', 'x', 0};

  FDKstrncpy(buffer.data(), "abcdef", 3);

  EXPECT_EQ(std::memcmp(buffer.data(), "abc", 3), 0);
  EXPECT_EQ(buffer[3], 'x');
}

TEST(GenericStdsTest, StrncmpMatchesSharedPrefixWithinCount) {
  EXPECT_EQ(FDKstrncmp("abcd", "abce", 3), 0);
}

TEST(GenericStdsTest, StrstrFindsSubstringStart) {
  EXPECT_NE(FDKstrstr("abcd", "bc"), nullptr);
}

TEST(GenericStdsTest, StrchrFindsRequestedCharacter) {
  std::array<char, 8> buffer = {};

  FDKstrcpy(buffer.data(), "abcd");

  EXPECT_EQ(FDKstrchr(buffer.data(), 'c'), buffer.data() + 2);
}

TEST(GenericStdsTest, MemcpyCopiesNonOverlappingBytes) {
  std::array<char, 8> buffer = {};

  FDKstrcpy(buffer.data(), "abcd");
  FDKmemcpy(buffer.data() + 4, buffer.data(), 4);

  EXPECT_EQ(FDKmemcmp(buffer.data() + 4, "abcd", 4), 0);
}

TEST(GenericStdsTest, MemmoveSupportsOverlappingRanges) {
  std::array<char, 8> moved = {'a', 'b', 'c', 'd', 0, 0, 0, 0};

  FDKmemmove(moved.data() + 1, moved.data(), 4);

  EXPECT_EQ(std::string(moved.data(), 5), "aabcd");
}

TEST(GenericStdsTest, MemsetFillsRequestedPrefix) {
  std::array<char, 8> buffer = {};

  FDKmemset(buffer.data(), 'x', 3);

  EXPECT_EQ(std::string(buffer.data(), 3), "xxx");
}

TEST(GenericStdsTest, MemclearResetsBytesToZero) {
  std::array<char, 8> buffer = {'a', 'b', 'c', 'd', 'e', 'f', 'g', 'h'};

  FDKmemclear(buffer.data(), buffer.size());

  EXPECT_EQ(FDKmemcmp(buffer.data(), "\0\0\0\0\0\0\0\0", buffer.size()), 0);
}

TEST(GenericStdsTest, EndianHelpersMatchNativeLayoutForHost) {
  const uint16_t value = 0x0102u;
  const bool isLittleEndian = *reinterpret_cast<const unsigned char*>(&value) == 0x02u;

  EXPECT_EQ(IS_LITTLE_ENDIAN(), isLittleEndian ? 1 : 0);
  if (isLittleEndian) {
    EXPECT_EQ(TO_LITTLE_ENDIAN(0x11223344u), 0x11223344u);
  } else {
    EXPECT_EQ(TO_LITTLE_ENDIAN(0x11223344u), 0x44332211u);
  }
}

TEST(GenericStdsTest, ToLittleEndianSwapsBytesWhenBigEndianIsRequested) {
  EXPECT_EQ(FDKtoLittleEndianWithFlag(0x11223344u, 0), 0x44332211u);
}

TEST(GenericStdsTest, GetcharReadsQueuedStdinByte) {
  ASSERT_NE(ungetc('Q', stdin), EOF);
  EXPECT_EQ(FDKgetchar(), 'Q');
}

TEST(GenericStdsTest, SprintfFormatsIntoCallerBuffer) {
  std::array<char, 32> buffer = {};

  const INT chars = FDKsprintf(buffer.data(), "%s %d", "value", 7);

  EXPECT_EQ(chars, 7);
  EXPECT_STREQ(buffer.data(), "value 7");
}

TEST(GenericStdsTest, PrintfWritesToCapturedStdout) {
  testing::internal::CaptureStdout();
  FDKprintf("%s %d", "out", 5);
  const std::string output = testing::internal::GetCapturedStdout();

  EXPECT_EQ(output, "out 5");
}

TEST(GenericStdsTest, PrintfErrWritesToCapturedStderr) {
  testing::internal::CaptureStderr();
  FDKprintfErr("%s %d", "err", 6);
  const std::string output = testing::internal::GetCapturedStderr();

  EXPECT_EQ(output, "err 6");
}

TEST(GenericStdsTest, FprintfWritesFormattedBytesToFile) {
  TempFilePath path("genericStds_fprintf.txt");

  FDKFILE* file = FDKfopen(path.c_str(), "wb+");
  ASSERT_NE(file, nullptr);

  EXPECT_EQ(FDKfprintf(file, "%s=%d", "value", 9), 7);
  EXPECT_EQ(FDKfflush(file), 0);
  EXPECT_EQ(FDKfseek(file, 0, FDKSEEK_SET), 0);

  std::array<char, 16> buffer = {};
  EXPECT_EQ(FDKfread(buffer.data(), 1, 7, file), 7u);
  EXPECT_EQ(std::string(buffer.data(), 7), "value=9");

  EXPECT_EQ(FDKfclose(file), 0);
}

TEST(GenericStdsTest, FopenReturnsNullForMissingFileInReadMode) {
  TempFilePath path("genericStds_missing.txt");

  EXPECT_EQ(FDKfopen(path.c_str(), "rb"), nullptr);
}

TEST(GenericStdsTest, FileWrappersSupportRoundTripReadWriteAndSeek) {
  TempFilePath path("genericStds_roundtrip.bin");
  std::array<unsigned char, 4> bytes = {1, 2, 3, 4};
  std::array<unsigned char, 4> loaded = {};

  FDKFILE* file = FDKfopen(path.c_str(), "wb+");
  ASSERT_NE(file, nullptr);

  EXPECT_EQ(FDKfwrite(bytes.data(), 1, bytes.size(), file), bytes.size());
  EXPECT_EQ(FDKfflush(file), 0);
  EXPECT_EQ(FDKftell(file), 4);
  EXPECT_EQ(FDKfseek(file, 0, FDKSEEK_SET), 0);
  EXPECT_EQ(FDKfread(loaded.data(), 1, loaded.size(), file), loaded.size());
  EXPECT_EQ(loaded, bytes);
  EXPECT_EQ(FDKfeof(file), 0);
  FDKrewind(file);
  EXPECT_EQ(FDKfclose(file), 0);
}

TEST(GenericStdsTest, FreadELReturnsElementCountForNativeWidthValues) {
  TempFilePath path("genericStds_native_endian.bin");
  const std::array<unsigned char, 4> native = {0x78, 0x56, 0x34, 0x12};
  std::array<unsigned char, 4> loadedNative = {};

  FDKFILE* writer = FDKfopen(path.c_str(), "wb");
  ASSERT_NE(writer, nullptr);
  EXPECT_EQ(FDKfwrite_EL(native.data(), 1, native.size(), writer), native.size());
  EXPECT_EQ(FDKfclose(writer), 0);

  FDKFILE* reader = FDKfopen(path.c_str(), "rb");
  ASSERT_NE(reader, nullptr);
  EXPECT_EQ(FDKfread_EL(loadedNative.data(), 1, loadedNative.size(), reader),
            loadedNative.size());
  EXPECT_EQ(loadedNative, native);
  EXPECT_EQ(FDKfclose(reader), 0);
}

TEST(GenericStdsTest, FreadELSignExtendsSigned24BitValues) {
  TempFilePath path("genericStds_signed24.bin");
  const std::array<unsigned char, 6> signed24 = {0x01, 0x02, 0x80, 0x03, 0x04, 0x7f};
  std::array<LONG, 2> loaded24 = {};

  WriteTempFile(path, signed24);

  FDKFILE* reader = FDKfopen(path.c_str(), "rb");
  ASSERT_NE(reader, nullptr);
  EXPECT_EQ(FDKfread_EL(loaded24.data(), 3, loaded24.size(), reader), loaded24.size());
  EXPECT_EQ(static_cast<unsigned long>(loaded24[0]) & 0xffffffffUL, 0xff800201UL);
  EXPECT_EQ(static_cast<unsigned long>(loaded24[1]) & 0xffffffffUL, 0x007f0403UL);
  EXPECT_EQ(FDKfclose(reader), 0);
}

TEST(GenericStdsTest, FreadELReturnsPartialCountWhenNativeWidthReadIsShort) {
  TempFilePath path("genericStds_short_native.bin");
  const std::array<unsigned char, 2> bytes = {0x11, 0x22};
  std::array<unsigned char, 4> loaded = {};

  WriteTempFile(path, bytes);

  FDKFILE* reader = FDKfopen(path.c_str(), "rb");
  ASSERT_NE(reader, nullptr);
  EXPECT_EQ(FDKfread_EL(loaded.data(), 2, 2, reader), 1u);
  EXPECT_EQ(FDKfclose(reader), 0);
}

TEST(GenericStdsTest, FreadELReturnsByteCountWhenSigned24ReadIsShort) {
  TempFilePath path("genericStds_short_24.bin");
  const std::array<unsigned char, 2> bytes = {0x01, 0x02};
  std::array<LONG, 1> loaded = {};

  WriteTempFile(path, bytes);

  FDKFILE* reader = FDKfopen(path.c_str(), "rb");
  ASSERT_NE(reader, nullptr);
  EXPECT_EQ(FDKfread_EL(loaded.data(), 3, 1, reader), 2u);
  EXPECT_EQ(FDKfclose(reader), 0);
}

TEST(GenericStdsTest, FileWrappersReadLinesWithFgets) {
  TempFilePath path("genericStds_lines.txt");
  char line[16] = {};

  FDKFILE* writer = FDKfopen(path.c_str(), "wb");
  ASSERT_NE(writer, nullptr);
  const char text[] = "alpha\nbeta\n";
  EXPECT_EQ(FDKfwrite(text, 1, sizeof(text) - 1, writer), sizeof(text) - 1);
  EXPECT_EQ(FDKfclose(writer), 0);

  FDKFILE* reader = FDKfopen(path.c_str(), "rb");
  ASSERT_NE(reader, nullptr);
  ASSERT_NE(FDKfgets(line, sizeof(line), reader), nullptr);
  EXPECT_STREQ(line, "alpha\n");
  EXPECT_EQ(FDKfclose(reader), 0);
}

TEST(GenericStdsTest, FwriteELReversesEachElementWhenBigEndianIsRequested) {
  TempFilePath path("genericStds_big_endian_write.bin");
  const std::array<unsigned char, 4> native = {0x11, 0x22, 0x33, 0x44};
  std::array<unsigned char, 4> written = {};

  FDKFILE* writer = FDKfopen(path.c_str(), "wb");
  ASSERT_NE(writer, nullptr);
  EXPECT_EQ(FDKfwrite_EL_withEndianness(native.data(), 2, 2, writer, 0), 2u);
  EXPECT_EQ(FDKfclose(writer), 0);

  FDKFILE* reader = FDKfopen(path.c_str(), "rb");
  ASSERT_NE(reader, nullptr);
  EXPECT_EQ(FDKfread(written.data(), 1, written.size(), reader), written.size());
  EXPECT_EQ(FDKfclose(reader), 0);
  EXPECT_EQ((std::array<unsigned char, 4>{0x22, 0x11, 0x44, 0x33}), written);
}

TEST(GenericStdsTest, FreadELApplyEndiannessSwapsEachMultiByteElementWhenBigEndianIsRequested) {
  std::array<unsigned char, 4> bytes = {0x11, 0x22, 0x33, 0x44};

  FDKfread_EL_applyEndianness(bytes.data(), 2, 2, 0);

  EXPECT_EQ((std::array<unsigned char, 4>{0x22, 0x11, 0x44, 0x33}), bytes);
}

TEST(GenericStdsTest, FreadELApplyEndiannessLeavesSingleByteElementsUntouched) {
  std::array<unsigned char, 4> bytes = {0x11, 0x22, 0x33, 0x44};

  FDKfread_EL_applyEndianness(bytes.data(), 1, bytes.size(), 0);

  EXPECT_EQ((std::array<unsigned char, 4>{0x11, 0x22, 0x33, 0x44}), bytes);
}

TEST(GenericStdsTest, PrintDisclaimerWritesCopyrightNotice) {
  testing::internal::CaptureStdout();
  FDKprintDisclaimer();
  const std::string output = testing::internal::GetCapturedStdout();

  EXPECT_NE(output.find("protected by copyright law"), std::string::npos);
}
