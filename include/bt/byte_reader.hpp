#ifndef BT_BYTE_READER_HPP
#define BT_BYTE_READER_HPP

#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <span>

// Big-endian cursor over a borrowed byte span, used by the ITCH framer/decoder
// (see M1 design doc). Multi-byte values are assembled by explicit shifts/ORs:
// never reinterpret_cast or memcpy-as-integer over the buffer (aliasing and
// endianness portability). Each read has a precondition that enough bytes
// remain; this is asserted (debug builds catch misuse) but not runtime-checked
// on the hot path -- lengths are validated upstream before decoding.
namespace bt {

class ByteReader {
public:
  explicit ByteReader(std::span<const std::byte> data) noexcept : data_(data) {}

  std::uint8_t u8() noexcept {
    assert(remaining() >= 1);
    return static_cast<std::uint8_t>(data_[pos_++]);
  }

  char ch() noexcept {
    assert(remaining() >= 1);
    return static_cast<char>(data_[pos_++]);
  }

  std::uint16_t u16() noexcept {
    return static_cast<std::uint16_t>(assemble(2));
  }

  std::uint32_t u32() noexcept {
    return static_cast<std::uint32_t>(assemble(4));
  }

  // 6-byte big-endian value zero-extended into a uint64 (no sign extension).
  std::uint64_t u48() noexcept { return assemble(6); }

  std::uint64_t u64() noexcept { return assemble(8); }

  template <std::size_t N> std::array<char, N> bytes() noexcept {
    assert(remaining() >= N);
    std::array<char, N> out{};
    for (std::size_t i = 0; i < N; ++i) {
      out[i] = static_cast<char>(data_[pos_ + i]);
    }
    pos_ += N;
    return out;
  }

  [[nodiscard]] std::size_t remaining() const noexcept {
    return data_.size() - pos_;
  }

private:
  // Big-endian assembly in an unsigned accumulator with an unsigned shift
  // amount; n is asserted to fit the remaining bytes by each caller.
  std::uint64_t assemble(std::size_t n) noexcept {
    assert(remaining() >= n);
    std::uint64_t v = 0;
    for (std::size_t i = 0; i < n; ++i) {
      v = (v << 8U) | byte_at(pos_ + i);
    }
    pos_ += n;
    return v;
  }

  [[nodiscard]] std::uint64_t byte_at(std::size_t i) const noexcept {
    return static_cast<std::uint64_t>(std::to_integer<std::uint8_t>(data_[i]));
  }

  std::span<const std::byte> data_;
  std::size_t pos_{0};
};

} // namespace bt

#endif // BT_BYTE_READER_HPP
