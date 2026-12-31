#include "bt/byte_source.hpp"
#include "bt/framer.hpp"

#include <gtest/gtest.h>

#include <cstddef>
#include <initializer_list>
#include <span>
#include <vector>

namespace {

using namespace bt;

constexpr std::byte B(unsigned v) {
  return std::byte{static_cast<unsigned char>(v)};
}

// Appends a single framed message to buf: a 2-byte big-endian length prefix
// (payload size) followed by the payload bytes. The length is derived from the
// payload so a test cannot accidentally desynchronise prefix and body.
void append_frame(std::vector<std::byte>& buf,
                  std::initializer_list<std::byte> payload) {
  const std::size_t len = payload.size();
  buf.push_back(B((len >> 8) & 0xFF)); // high byte first (big-endian)
  buf.push_back(B(len & 0xFF));        // low byte
  for (std::byte b : payload) {
    buf.push_back(b);
  }
}

// Compares a returned payload span to the expected bytes, byte for byte.
::testing::AssertionResult SpanEquals(std::span<const std::byte> got,
                                      std::initializer_list<std::byte> want) {
  if (got.size() != want.size()) {
    return ::testing::AssertionFailure()
           << "size mismatch: got " << got.size() << " want " << want.size();
  }
  std::size_t i = 0;
  for (std::byte b : want) {
    if (got[i] != b) {
      return ::testing::AssertionFailure()
             << "byte mismatch at index " << i << ": got "
             << static_cast<unsigned>(got[i]) << " want "
             << static_cast<unsigned>(b);
    }
    ++i;
  }
  return ::testing::AssertionSuccess();
}

// An empty source yields a clean end of stream on the very first call.
TEST(Framer, EmptySourceIsCleanEof) {
  // arrange
  std::vector<std::byte> buf; // no bytes at all
  InMemoryByteSource src(std::span<const std::byte>(buf.data(), buf.size()));
  Framer framer(src);

  // act
  auto result = framer.next();

  // assert: a value holding nullopt means the stream ended at a boundary.
  ASSERT_TRUE(result.has_value());
  EXPECT_FALSE(result->has_value());
}

// A single well-formed frame returns exactly its payload (type byte + body),
// and the following call reports a clean EOF.
TEST(Framer, SingleFrameThenEof) {
  // arrange: type 'A' plus a 3-byte body.
  std::vector<std::byte> buf;
  append_frame(buf, {B('A'), B(0x11), B(0x22), B(0x33)});
  InMemoryByteSource src(std::span<const std::byte>(buf.data(), buf.size()));
  Framer framer(src);

  // act
  auto first = framer.next();

  // assert: payload matches the bytes after the length prefix.
  ASSERT_TRUE(first.has_value());
  ASSERT_TRUE(first->has_value());
  EXPECT_TRUE(SpanEquals(**first, {B('A'), B(0x11), B(0x22), B(0x33)}));

  // act & assert: next call is a clean EOF at the boundary.
  auto second = framer.next();
  ASSERT_TRUE(second.has_value());
  EXPECT_FALSE(second->has_value());
}

// Several back-to-back frames are returned in order, then a clean EOF.
TEST(Framer, MultipleFramesInOrderThenEof) {
  // arrange: three frames of differing sizes.
  std::vector<std::byte> buf;
  append_frame(buf, {B('S'), B(0x01)});
  append_frame(buf, {B('A'), B(0x02), B(0x03), B(0x04)});
  append_frame(buf, {B('X')});
  InMemoryByteSource src(std::span<const std::byte>(buf.data(), buf.size()));
  Framer framer(src);

  // act & assert: each payload returned in arrival order.
  auto f1 = framer.next();
  ASSERT_TRUE(f1.has_value());
  ASSERT_TRUE(f1->has_value());
  EXPECT_TRUE(SpanEquals(**f1, {B('S'), B(0x01)}));

  auto f2 = framer.next();
  ASSERT_TRUE(f2.has_value());
  ASSERT_TRUE(f2->has_value());
  EXPECT_TRUE(SpanEquals(**f2, {B('A'), B(0x02), B(0x03), B(0x04)}));

  auto f3 = framer.next();
  ASSERT_TRUE(f3.has_value());
  ASSERT_TRUE(f3->has_value());
  EXPECT_TRUE(SpanEquals(**f3, {B('X')}));

  // assert: clean EOF after the last frame.
  auto end = framer.next();
  ASSERT_TRUE(end.has_value());
  EXPECT_FALSE(end->has_value());
}

// A non-zero high byte in the length prefix (256 = {0x01,0x00}) must be read
// big-endian: a little-endian misread would see length 1 and truncate.
TEST(Framer, BigEndianLengthHighByte) {
  // arrange: length 256, with a recognisable first and last payload byte.
  std::vector<std::byte> buf;
  buf.push_back(B(0x01)); // high byte -> 256
  buf.push_back(B(0x00)); // low byte
  std::vector<std::byte> payload(256, B(0xAB));
  payload.front() = B('Z');
  payload.back() = B('Q');
  for (std::byte b : payload) {
    buf.push_back(b);
  }
  InMemoryByteSource src(std::span<const std::byte>(buf.data(), buf.size()));
  Framer framer(src);

  // act
  auto result = framer.next();

  // assert: full 256-byte payload with correct boundary bytes.
  ASSERT_TRUE(result.has_value());
  ASSERT_TRUE(result->has_value());
  std::span<const std::byte> got = **result;
  ASSERT_EQ(got.size(), 256u);
  EXPECT_EQ(got.front(), B('Z'));
  EXPECT_EQ(got.back(), B('Q'));
}

// A length-1 frame yields a single-byte payload span holding that byte.
TEST(Framer, SingleBytePayload) {
  // arrange
  std::vector<std::byte> buf;
  append_frame(buf, {B('H')});
  InMemoryByteSource src(std::span<const std::byte>(buf.data(), buf.size()));
  Framer framer(src);

  // act
  auto result = framer.next();

  // assert
  ASSERT_TRUE(result.has_value());
  ASSERT_TRUE(result->has_value());
  EXPECT_TRUE(SpanEquals(**result, {B('H')}));
}

// A length prefix cut short (one byte then EOF) is a TruncatedLengthPrefix
// error, not a clean EOF.
TEST(Framer, TruncatedLengthPrefix) {
  // arrange: a lone high byte with no low byte to follow.
  std::vector<std::byte> buf{B(0x00)};
  InMemoryByteSource src(std::span<const std::byte>(buf.data(), buf.size()));
  Framer framer(src);

  // act
  auto result = framer.next();

  // assert
  ASSERT_FALSE(result.has_value());
  EXPECT_EQ(result.error(), FramingError::TruncatedLengthPrefix);
}

// A prefix promising more payload than remains is a TruncatedMessage error.
TEST(Framer, TruncatedMessage) {
  // arrange: prefix says 5 bytes, only 3 follow.
  std::vector<std::byte> buf;
  buf.push_back(B(0x00));
  buf.push_back(B(0x05));
  buf.push_back(B('A'));
  buf.push_back(B('B'));
  buf.push_back(B('C'));
  InMemoryByteSource src(std::span<const std::byte>(buf.data(), buf.size()));
  Framer framer(src);

  // act
  auto result = framer.next();

  // assert
  ASSERT_FALSE(result.has_value());
  EXPECT_EQ(result.error(), FramingError::TruncatedMessage);
}

// A zero-length frame ({0x00,0x00}) is rejected rather than returning an empty
// payload.
TEST(Framer, ZeroLengthFrame) {
  // arrange
  std::vector<std::byte> buf{B(0x00), B(0x00)};
  InMemoryByteSource src(std::span<const std::byte>(buf.data(), buf.size()));
  Framer framer(src);

  // act
  auto result = framer.next();

  // assert
  ASSERT_FALSE(result.has_value());
  EXPECT_EQ(result.error(), FramingError::ZeroLengthFrame);
}

// A valid frame followed by a truncated one: the first is returned intact, the
// second surfaces the truncation error.
TEST(Framer, ValidFrameThenTruncated) {
  // arrange: one complete frame, then a prefix claiming 4 bytes with only 1.
  std::vector<std::byte> buf;
  append_frame(buf, {B('A'), B(0x01), B(0x02)});
  buf.push_back(B(0x00));
  buf.push_back(B(0x04)); // claims 4 payload bytes
  buf.push_back(B('Z'));  // only 1 provided
  InMemoryByteSource src(std::span<const std::byte>(buf.data(), buf.size()));
  Framer framer(src);

  // act & assert: first frame is well-formed.
  auto first = framer.next();
  ASSERT_TRUE(first.has_value());
  ASSERT_TRUE(first->has_value());
  EXPECT_TRUE(SpanEquals(**first, {B('A'), B(0x01), B(0x02)}));

  // act & assert: second frame is truncated.
  auto second = framer.next();
  ASSERT_FALSE(second.has_value());
  EXPECT_EQ(second.error(), FramingError::TruncatedMessage);
}

} // namespace
