#include <array>
#include <cstdint>
#include <cstdio>
#include <string>

#include <unistd.h>

#include <gtest/gtest.h>

#include "genericStds.h"

namespace {

std::string MakeTempPath(const char* suffix) {
  char path[] = "/tmp/fdk-aac-genericStds-XXXXXX";
  const int fd = mkstemp(path);
  EXPECT_NE(fd, -1);
  if (fd != -1) {
    close(fd);
  }

  std::string result = path;
  result += "-";
  result += suffix;

  std::remove(path);
  return result;
}

class TempFilePath {
 public:
  explicit TempFilePath(const char* suffix) : path_(MakeTempPath(suffix)) {}

  ~TempFilePath() {
    std::remove(path_.c_str());
  }

  const char* c_str() const { return path_.c_str(); }

 private:
  std::string path_;
};

}  // namespace

TEST(GenericStdsTest, AlignedAllocatorsReturnAlignedPointers) {
  void* aligned = FDKaalloc(32, 16);
  void* alignedL = FDKaalloc_L(32, 16, SECT_DATA_L1);

  ASSERT_NE(aligned, nullptr);
  ASSERT_NE(alignedL, nullptr);
  EXPECT_EQ(reinterpret_cast<uintptr_t>(aligned) % sizeof(void*), 0u);
  EXPECT_EQ(reinterpret_cast<uintptr_t>(alignedL) % sizeof(void*), 0u);

  FDKafree(aligned);
  FDKafree_L(alignedL);
}

TEST(GenericStdsTest, MemoryAndStringWrappersMirrorStandardBehavior) {
  std::array<char, 8> buffer = {};
  std::array<char, 8> moved = {'a', 'b', 'c', 'd', 0, 0, 0, 0};

  FDKstrcpy(buffer.data(), "abcd");
  EXPECT_EQ(FDKstrlen(buffer.data()), 4u);
  EXPECT_EQ(FDKstrcmp(buffer.data(), "abcd"), 0);
  EXPECT_EQ(FDKstrncmp(buffer.data(), "abce", 3), 0);
  EXPECT_NE(FDKstrstr(buffer.data(), "bc"), nullptr);
  EXPECT_EQ(FDKstrchr(buffer.data(), 'c'), buffer.data() + 2);

  FDKmemcpy(buffer.data() + 4, buffer.data(), 4);
  EXPECT_EQ(FDKmemcmp(buffer.data() + 4, "abcd", 4), 0);

  FDKmemmove(moved.data() + 1, moved.data(), 4);
  EXPECT_EQ(std::string(moved.data(), 5), "aabcd");

  FDKmemset(buffer.data(), 'x', 3);
  EXPECT_EQ(std::string(buffer.data(), 3), "xxx");
  FDKmemclear(buffer.data(), buffer.size());
  EXPECT_EQ(FDKmemcmp(buffer.data(), "\0\0\0\0\0\0\0\0", buffer.size()), 0);
}

TEST(GenericStdsTest, EndianHelpersReportLittleEndianPlatform) {
  ASSERT_EQ(IS_LITTLE_ENDIAN(), 1);
  EXPECT_EQ(TO_LITTLE_ENDIAN(0x11223344u), 0x11223344u);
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

TEST(GenericStdsTest, EndianAwareFileHelpersHandleNativeAnd24BitReads) {
  TempFilePath path("genericStds_endian.bin");
  const std::array<unsigned char, 4> native = {0x78, 0x56, 0x34, 0x12};
  const std::array<unsigned char, 6> signed24 = {0x01, 0x02, 0x80, 0x03, 0x04, 0x7f};
  std::array<unsigned char, 4> loadedNative = {};
  std::array<LONG, 2> loaded24 = {};

  FDKFILE* writer = FDKfopen(path.c_str(), "wb");
  ASSERT_NE(writer, nullptr);
  EXPECT_EQ(FDKfwrite_EL(native.data(), 1, native.size(), writer), native.size());
  EXPECT_EQ(FDKfwrite(signed24.data(), 1, signed24.size(), writer), signed24.size());
  EXPECT_EQ(FDKfclose(writer), 0);

  FDKFILE* reader = FDKfopen(path.c_str(), "rb");
  ASSERT_NE(reader, nullptr);
  EXPECT_EQ(FDKfread_EL(loadedNative.data(), 1, loadedNative.size(), reader),
            loadedNative.size());
  EXPECT_EQ(loadedNative, native);
  EXPECT_EQ(FDKfread_EL(loaded24.data(), 3, loaded24.size(), reader), loaded24.size());
  EXPECT_EQ(static_cast<unsigned long>(loaded24[0]) & 0xffffffffUL, 0xff800201UL);
  EXPECT_EQ(static_cast<unsigned long>(loaded24[1]) & 0xffffffffUL, 0x007f0403UL);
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
