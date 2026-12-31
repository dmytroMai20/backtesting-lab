#include "bt/byte_reader.hpp"
#include "bt/byte_source.hpp"

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace {

using namespace bt;

template <std::size_t N>
std::span<const std::byte> as_span(const std::array<std::byte, N>& a) {
  return std::span<const std::byte>(a.data(), a.size());
}

constexpr std::byte B(unsigned v) {
  return std::byte{static_cast<unsigned char>(v)};
}

// u8 reads consecutive single bytes at both extremes of the range.
TEST(ByteReader, U8) {
  // arrange
  std::array<std::byte, 2> buf{B(0x00), B(0xFF)};
  ByteReader r(as_span(buf));
  // act & assert
  EXPECT_EQ(r.u8(), 0x00u);
  EXPECT_EQ(r.u8(), 0xFFu);
}

// ch reads bytes as chars in order.
TEST(ByteReader, Ch) {
  // arrange
  std::array<std::byte, 3> buf{B('A'), B('B'), B('C')};
  ByteReader r(as_span(buf));
  // act & assert
  EXPECT_EQ(r.ch(), 'A');
  EXPECT_EQ(r.ch(), 'B');
  EXPECT_EQ(r.ch(), 'C');
}

// u16 decodes two bytes as a big-endian unsigned value.
TEST(ByteReader, U16BigEndian) {
  // arrange
  std::array<std::byte, 2> buf{B(0x12), B(0x34)};
  ByteReader r(as_span(buf));
  // act & assert
  EXPECT_EQ(r.u16(), 0x1234u);
}

// u32 decodes four bytes as a big-endian unsigned value.
TEST(ByteReader, U32BigEndian) {
  // arrange
  std::array<std::byte, 4> buf{B(0x12), B(0x34), B(0x56), B(0x78)};
  ByteReader r(as_span(buf));
  // act & assert
  EXPECT_EQ(r.u32(), 0x12345678u);
}

// u64 decodes eight bytes as a big-endian unsigned value.
TEST(ByteReader, U64BigEndian) {
  // arrange
  std::array<std::byte, 8> buf{B(0x01), B(0x23), B(0x45), B(0x67),
                               B(0x89), B(0xAB), B(0xCD), B(0xEF)};
  ByteReader r(as_span(buf));
  // act & assert
  EXPECT_EQ(r.u64(), 0x0123456789ABCDEFull);
}

// u16 handles the all-ones maximum without overflow.
TEST(ByteReader, U16MaxValue) {
  // arrange
  std::array<std::byte, 2> buf{B(0xFF), B(0xFF)};
  ByteReader r(as_span(buf));
  // act & assert
  EXPECT_EQ(r.u16(), 0xFFFFu);
}

// u32 handles the all-ones maximum without overflow.
TEST(ByteReader, U32MaxValue) {
  // arrange
  std::array<std::byte, 4> buf{B(0xFF), B(0xFF), B(0xFF), B(0xFF)};
  ByteReader r(as_span(buf));
  // act & assert
  EXPECT_EQ(r.u32(), 0xFFFFFFFFu);
}

// bytes<N> copies a fixed-width field verbatim, including padding spaces.
TEST(ByteReader, BytesReturnsFixedAscii) {
  // arrange
  std::array<std::byte, 8> buf{B('A'), B('A'), B('P'), B('L'),
                               B(' '), B(' '), B(' '), B(' ')};
  ByteReader r(as_span(buf));
  // act
  std::array<char, 8> got = r.bytes<8>();
  // assert
  std::array<char, 8> want{'A', 'A', 'P', 'L', ' ', ' ', ' ', ' '};
  EXPECT_EQ(got, want);
}

// remaining() reports the full span size before any read.
TEST(ByteReader, RemainingStartsAtSpanSize) {
  // arrange
  std::array<std::byte, 5> buf{B(1), B(2), B(3), B(4), B(5)};
  ByteReader r(as_span(buf));
  // act & assert
  EXPECT_EQ(r.remaining(), 5u);
}

// An empty span has nothing remaining.
TEST(ByteReader, EmptySpanHasZeroRemaining) {
  // arrange
  std::array<std::byte, 0> buf{};
  ByteReader r(as_span(buf));
  // act & assert
  EXPECT_EQ(r.remaining(), 0u);
}

// Mixed-width reads consume the cursor in order and remaining() tracks each
// field's size.
TEST(ByteReader, SequentialReadsAdvanceCursor) {
  // arrange
  std::array<std::byte, 21> buf{
      B(0x41),                                              // ch  'A'
      B(0x07),                                              // u8  7
      B(0x12), B(0x34),                                     // u16 0x1234
      B(0xDE), B(0xAD), B(0xBE), B(0xEF),                   // u32
      B(0x11), B(0x22), B(0x33), B(0x44), B(0x55), B(0x66), // u48
      B(0x01), B(0x02), B(0x03), B(0x04), B(0x05), B(0x06), B(0x07)}; // 7 bytes
  ByteReader r(as_span(buf));
  // act & assert
  EXPECT_EQ(r.remaining(), 21u);

  EXPECT_EQ(r.ch(), 'A');
  EXPECT_EQ(r.remaining(), 20u);

  EXPECT_EQ(r.u8(), 7u);
  EXPECT_EQ(r.remaining(), 19u);

  EXPECT_EQ(r.u16(), 0x1234u);
  EXPECT_EQ(r.remaining(), 17u);

  EXPECT_EQ(r.u32(), 0xDEADBEEFu);
  EXPECT_EQ(r.remaining(), 13u);

  EXPECT_EQ(r.u48(), 0x112233445566ull);
  EXPECT_EQ(r.remaining(), 7u);

  std::array<char, 7> tail = r.bytes<7>();
  std::array<char, 7> want{1, 2, 3, 4, 5, 6, 7};
  EXPECT_EQ(tail, want);
  EXPECT_EQ(r.remaining(), 0u);
}

// Reading exactly the whole span leaves nothing remaining.
TEST(ByteReader, ReadingWholeSpanLeavesZeroRemaining) {
  // arrange
  std::array<std::byte, 8> buf{B(0), B(0), B(0), B(0), B(0), B(0), B(0), B(0)};
  ByteReader r(as_span(buf));
  // act
  (void)r.u64();
  // assert
  EXPECT_EQ(r.remaining(), 0u);
}

// u48 decodes the all-zero six-byte field as zero.
TEST(ByteReaderU48, AllZero) {
  // arrange
  std::array<std::byte, 6> buf{B(0), B(0), B(0), B(0), B(0), B(0)};
  ByteReader r(as_span(buf));
  // act & assert
  EXPECT_EQ(r.u48(), 0ull);
}

// u48 decodes the all-ones six-byte field as the 48-bit maximum.
TEST(ByteReaderU48, AllOnesIsMax48) {
  // arrange
  std::array<std::byte, 6> buf{B(0xFF), B(0xFF), B(0xFF),
                               B(0xFF), B(0xFF), B(0xFF)};
  ByteReader r(as_span(buf));
  // act & assert
  EXPECT_EQ(r.u48(), 0xFFFFFFFFFFFFull);
}

// u48 decodes a realistic nanoseconds-since-midnight timestamp.
TEST(ByteReaderU48, RealisticNanosSinceMidnight) {
  // arrange: 34,200,000,000,000 ns = 09:30:00.000000000 -> big-endian 6 bytes.
  constexpr std::uint64_t ns = 34'200'000'000'000ull;
  std::array<std::byte, 6> buf{B(0x1F), B(0x1A), B(0xCE),
                               B(0xD9), B(0xF0), B(0x00)};
  ByteReader r(as_span(buf));
  // act & assert
  EXPECT_EQ(r.u48(), ns);
}

// u48 treats the field as unsigned; a set top bit must not sign-extend.
TEST(ByteReaderU48, HighBitSetNoSignExtension) {
  // arrange: top byte's high bit set must not sign-extend into the upper 16
  // bits.
  std::array<std::byte, 6> buf{B(0x80), B(0), B(0), B(0), B(0), B(0)};
  ByteReader r(as_span(buf));
  // act & assert
  EXPECT_EQ(r.u48(), 0x800000000000ull);
}

// A read smaller than the source fills the buffer and advances the cursor so
// the next read continues where it stopped.
TEST(InMemoryByteSource, ReadSmallerThanSource) {
  // arrange
  std::array<std::byte, 6> src{B(10), B(20), B(30), B(40), B(50), B(60)};
  InMemoryByteSource s(as_span(src));

  // act & assert
  std::array<std::byte, 4> dst{};
  EXPECT_EQ(s.read(dst), 4u);
  EXPECT_EQ(dst[0], B(10));
  EXPECT_EQ(dst[1], B(20));
  EXPECT_EQ(dst[2], B(30));
  EXPECT_EQ(dst[3], B(40));

  // Cursor advanced: the next read continues from where we stopped.
  std::array<std::byte, 2> dst2{};
  EXPECT_EQ(s.read(dst2), 2u);
  EXPECT_EQ(dst2[0], B(50));
  EXPECT_EQ(dst2[1], B(60));
}

// Reading exactly the remainder succeeds, and the next read is a clean EOF.
TEST(InMemoryByteSource, ReadExactlyTheRemainder) {
  // arrange
  std::array<std::byte, 3> src{B(1), B(2), B(3)};
  InMemoryByteSource s(as_span(src));

  // act & assert
  std::array<std::byte, 3> dst{};
  EXPECT_EQ(s.read(dst), 3u);
  EXPECT_EQ(dst[0], B(1));
  EXPECT_EQ(dst[1], B(2));
  EXPECT_EQ(dst[2], B(3));

  // Exhausted: a further read is a clean EOF.
  std::array<std::byte, 1> dst2{};
  EXPECT_EQ(s.read(dst2), 0u);
}

// A request larger than the remainder returns a short read, then EOF.
TEST(InMemoryByteSource, ShortReadNearEndThenEof) {
  // arrange
  std::array<std::byte, 3> src{B(7), B(8), B(9)};
  InMemoryByteSource s(as_span(src));

  // act & assert: ask for more than remains; short read returns only the
  // available count.
  std::array<std::byte, 5> dst{};
  EXPECT_EQ(s.read(dst), 3u);
  EXPECT_EQ(dst[0], B(7));
  EXPECT_EQ(dst[1], B(8));
  EXPECT_EQ(dst[2], B(9));

  // Next read at EOF returns 0.
  std::array<std::byte, 5> dst2{};
  EXPECT_EQ(s.read(dst2), 0u);
}

// An empty source reports EOF immediately.
TEST(InMemoryByteSource, EmptySourceReturnsZero) {
  // arrange
  std::array<std::byte, 0> src{};
  InMemoryByteSource s(as_span(src));

  // act & assert
  std::array<std::byte, 4> dst{};
  EXPECT_EQ(s.read(dst), 0u);
}

// A zero-size destination reads nothing and must not consume the source.
TEST(InMemoryByteSource, ZeroSizeDstReturnsZero) {
  // arrange
  std::array<std::byte, 3> src{B(1), B(2), B(3)};
  InMemoryByteSource s(as_span(src));

  // act & assert
  std::span<std::byte> empty_dst{};
  EXPECT_EQ(s.read(empty_dst), 0u);

  // A zero-size read must not consume the source.
  std::array<std::byte, 3> dst{};
  EXPECT_EQ(s.read(dst), 3u);
  EXPECT_EQ(dst[0], B(1));
}

// Reading in fixed-size chunks until EOF reconstructs the full byte sequence.
TEST(InMemoryByteSource, ChunkedReadsReconstructFullSequence) {
  // arrange
  std::array<std::byte, 10> src{B(0), B(1), B(2), B(3), B(4),
                                B(5), B(6), B(7), B(8), B(9)};
  InMemoryByteSource s(as_span(src));

  // act
  std::vector<std::byte> out;
  std::array<std::byte, 3> dst{};
  for (;;) {
    std::size_t n = s.read(dst);
    for (std::size_t i = 0; i < n; ++i) {
      out.push_back(dst[i]);
    }
    if (n < dst.size()) {
      break; // short read => EOF reached
    }
  }

  // assert
  ASSERT_EQ(out.size(), src.size());
  for (std::size_t i = 0; i < src.size(); ++i) {
    EXPECT_EQ(out[i], src[i]) << "at index " << i;
  }
}

} // namespace
