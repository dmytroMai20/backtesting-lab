#ifndef BT_FRAMER_HPP
#define BT_FRAMER_HPP

#include "bt/byte_reader.hpp"
#include "bt/byte_source.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <vector>

// Splits a BinaryFILE byte stream into ITCH messages using the 2-byte
// big-endian length prefix (see M1 design doc, Framer stage). next() yields a
// span over the payload (message type byte + body, prefix excluded) that views
// a reused internal buffer and is valid only until the following next() call.
namespace bt {

enum class FramingError : std::uint8_t {
  TruncatedLengthPrefix,
  TruncatedMessage,
  ZeroLengthFrame
};

class Framer {
public:
  explicit Framer(ByteSource& source) noexcept : source_(&source) {}

  std::expected<std::optional<std::span<const std::byte>>, FramingError>
  next() {
    std::array<std::byte, 2> prefix{};
    const std::size_t got = source_->read(prefix);
    if (got == 0) {
      return std::optional<std::span<const std::byte>>{std::nullopt};
    }
    if (got < prefix.size()) {
      return std::unexpected(FramingError::TruncatedLengthPrefix);
    }

    const std::uint16_t len = ByteReader(prefix).u16();
    if (len == 0) {
      return std::unexpected(FramingError::ZeroLengthFrame);
    }

    buffer_.resize(len);
    if (source_->read(buffer_) < len) {
      return std::unexpected(FramingError::TruncatedMessage);
    }
    return std::optional<std::span<const std::byte>>{
        std::span<const std::byte>(buffer_.data(), buffer_.size())};
  }

private:
  ByteSource* source_;
  std::vector<std::byte> buffer_;
};

} // namespace bt

#endif // BT_FRAMER_HPP
