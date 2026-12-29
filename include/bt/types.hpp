#ifndef BT_TYPES_HPP
#define BT_TYPES_HPP

#include <array>
#include <compare>
#include <cstddef>
#include <cstdint>
#include <string_view>

// Strong scalar value types for the normalised ITCH 5.0 event model (ADR-0003).
// Raw exchange units only: no floating point, no tick-size conversion.
namespace bt {

// Zero-overhead integer wrapper. The Tag makes each alias a distinct type, so
// values are not implicitly interchangeable (e.g. a locate for a ref).
template <typename Tag, typename Rep> struct StrongInteger {
  Rep value{};

  friend constexpr bool operator==(const StrongInteger&,
                                   const StrongInteger&) = default;
  friend constexpr auto operator<=>(const StrongInteger&,
                                    const StrongInteger&) = default;
};

using Shares = StrongInteger<struct SharesTag, std::uint32_t>;
using OrderRef = StrongInteger<struct OrderRefTag, std::uint64_t>;
using MatchNumber = StrongInteger<struct MatchNumberTag, std::uint64_t>;
using StockLocate = StrongInteger<struct StockLocateTag, std::uint16_t>;
using TrackingNumber = StrongInteger<struct TrackingNumberTag, std::uint16_t>;

// 8-byte wire share counts: Cross Trade shares, NOII paired/imbalance shares.
// Distinct from the 4-byte order Shares to avoid narrowing the wire value.
using CrossShares = StrongInteger<struct CrossSharesTag, std::uint64_t>;

// Nanoseconds since midnight (wire: 48-bit big-endian). A time-of-day offset,
// explicitly NOT a std::chrono time_point: no date and no timezone.
using ExchangeTimestamp =
    StrongInteger<struct ExchangeTimestampTag, std::uint64_t>;

// Price(4): integer in 1/10000 dollar, raw as on the wire. int64 backing gives
// headroom. Carries an explicit "no price" state for absent NOII prices; the
// absence is a named factory, not a magic value.
class Price {
public:
  using Rep = std::int64_t;

  constexpr Price() noexcept = default;

  static constexpr Price from_raw(Rep raw) noexcept {
    Price p;
    p.raw_ = raw;
    p.present_ = true;
    return p;
  }

  static constexpr Price none() noexcept { return Price{}; }

  [[nodiscard]] constexpr bool has_value() const noexcept { return present_; }

  // Precondition: has_value().
  [[nodiscard]] constexpr Rep raw() const noexcept { return raw_; }

  friend constexpr bool operator==(const Price&, const Price&) = default;
  friend constexpr auto operator<=>(const Price&, const Price&) = default;

private:
  Rep raw_{0};
  bool present_{false};
};

// Fixed-width, right-space-padded ASCII field stored exactly as on the wire.
template <std::size_t N> struct FixedAscii {
  std::array<char, N> data{};

  [[nodiscard]] constexpr std::string_view view() const noexcept {
    return std::string_view{data.data(), N};
  }

  // The symbol with trailing spaces removed; viewing only, allocates nothing.
  [[nodiscard]] constexpr std::string_view trimmed() const noexcept {
    std::size_t len = N;
    while (len > 0 && data[len - 1] == ' ') {
      --len;
    }
    return std::string_view{data.data(), len};
  }

  friend bool operator==(const FixedAscii&, const FixedAscii&) = default;
  friend auto operator<=>(const FixedAscii&, const FixedAscii&) = default;
};

using Stock = FixedAscii<8>; // 8-byte stock symbol
using Mpid = FixedAscii<4>;  // 4-byte market-participant attribution

} // namespace bt

#endif // BT_TYPES_HPP
