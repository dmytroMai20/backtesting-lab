#ifndef BT_BYTE_SOURCE_HPP
#define BT_BYTE_SOURCE_HPP

#include <algorithm>
#include <cstddef>
#include <span>

// Non-owning streaming byte consumer for the ingestion pipeline (see M1 design
// doc). read() copies up to dst.size() bytes and returns the count; a return
// smaller than dst.size() signals EOF. A zero-size dst is a no-op returning 0
// without consuming -- the one case where a 0 return is not EOF.
namespace bt {

class ByteSource {
public:
  ByteSource() = default;
  ByteSource(const ByteSource&) = default;
  ByteSource(ByteSource&&) = default;
  ByteSource& operator=(const ByteSource&) = default;
  ByteSource& operator=(ByteSource&&) = default;
  virtual ~ByteSource() = default;

  virtual std::size_t read(std::span<std::byte> dst) = 0;
};

// Borrows its span: the referenced bytes must outlive the source.
class InMemoryByteSource : public ByteSource {
public:
  explicit InMemoryByteSource(std::span<const std::byte> data) noexcept
      : data_(data) {}

  std::size_t read(std::span<std::byte> dst) override {
    const std::size_t n = std::min(dst.size(), data_.size() - pos_);
    std::copy_n(data_.begin() + static_cast<std::ptrdiff_t>(pos_), n,
                dst.begin());
    pos_ += n;
    return n;
  }

private:
  std::span<const std::byte> data_;
  std::size_t pos_{0};
};

} // namespace bt

#endif // BT_BYTE_SOURCE_HPP
