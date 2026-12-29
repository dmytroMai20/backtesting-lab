#ifndef BT_TYPES_HPP
#define BT_TYPES_HPP

#include <array>
#include <compare>
#include <cstddef>
#include <cstdint>
#include <string_view>

// Strong scalar value types for the normalised ITCH 5.0 event model (see M1
// design doc).
// Raw exchange units only: no floating point, no tick-size conversion.
namespace bt {

// Phantom Tag makes each alias a distinct type (no implicit interchange).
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

// 8-byte wire shares (Cross Trade, NOII); wider than Shares to avoid narrowing.
using CrossShares = StrongInteger<struct CrossSharesTag, std::uint64_t>;

// Nanoseconds since midnight (wire: 48-bit big-endian). A time-of-day offset,
// explicitly NOT a std::chrono time_point: no date and no timezone.
using ExchangeTimestamp =
    StrongInteger<struct ExchangeTimestampTag, std::uint64_t>;

// Price(4): integer in 1/10000 dollar, raw as on the wire. Carries an explicit
// "no price" state (named factory, not a magic value) for absent NOII prices.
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

using Stock = FixedAscii<8>;
using Mpid = FixedAscii<4>;

} // namespace bt

#endif // BT_TYPES_HPP
