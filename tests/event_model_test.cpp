#include "bt/enums.hpp"
#include "bt/events.hpp"
#include "bt/types.hpp"

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <type_traits>
#include <variant>

namespace {

using namespace bt;

// A strong-integer wrapper stores and returns the value it was constructed
// with, across its various underlying widths.
TEST(StrongInteger, StoresAndRetrievesValue) {
  // act & assert
  Shares s{100};
  EXPECT_EQ(s.value, 100u);

  OrderRef r{0xDEADBEEF};
  EXPECT_EQ(r.value, 0xDEADBEEFu);

  ExchangeTimestamp ts{34'200'000'000'000};
  EXPECT_EQ(ts.value, 34'200'000'000'000u);
}

// Strong integers compare by value, supporting equality and total ordering.
TEST(StrongInteger, EqualityAndOrdering) {
  // act & assert
  EXPECT_EQ(Shares{5}, Shares{5});
  EXPECT_NE(Shares{5}, Shares{6});

  EXPECT_LT(Shares{1}, Shares{2});
  EXPECT_GT(Shares{2}, Shares{1});
  EXPECT_LE(Shares{2}, Shares{2});
  EXPECT_GE(Shares{2}, Shares{2});

  EXPECT_EQ((Shares{1} <=> Shares{2}), std::strong_ordering::less);
  EXPECT_EQ((Shares{2} <=> Shares{2}), std::strong_ordering::equal);
}

// Distinct strong-integer tags are separate types and never implicitly
// interconvert, even when they share an underlying representation.
static_assert(!std::is_same_v<Shares, OrderRef>);
static_assert(!std::is_convertible_v<Shares, OrderRef>);
static_assert(!std::is_convertible_v<OrderRef, Shares>);
static_assert(!std::is_convertible_v<Shares, CrossShares>);
static_assert(!std::is_convertible_v<CrossShares, Shares>);
// Same Rep (uint16) but different tags must still not interconvert.
static_assert(!std::is_convertible_v<StockLocate, TrackingNumber>);
static_assert(!std::is_convertible_v<TrackingNumber, StockLocate>);
static_assert(!std::is_convertible_v<MatchNumber, OrderRef>);
static_assert(!std::is_convertible_v<ExchangeTimestamp, OrderRef>);

// A default-constructed Price and Price::none() both represent an absent price.
TEST(Price, DefaultIsAbsent) {
  // act & assert
  Price p;
  EXPECT_FALSE(p.has_value());
  EXPECT_FALSE(Price::none().has_value());
}

// from_raw yields a present price that round-trips its raw ticks, including
// zero.
TEST(Price, FromRawHasValueAndRoundTrips) {
  // act & assert
  Price p = Price::from_raw(123'4500);
  EXPECT_TRUE(p.has_value());
  EXPECT_EQ(p.raw(), 123'4500);

  Price zero = Price::from_raw(0);
  EXPECT_TRUE(zero.has_value());
  EXPECT_EQ(zero.raw(), 0);
}

// Absent (none) is distinct from a present zero price.
TEST(Price, NoneIsDistinctFromZero) {
  // act & assert
  EXPECT_NE(Price::none(), Price::from_raw(0));
  EXPECT_FALSE(Price::none() == Price::from_raw(0));
}

// Present prices compare by value and order; two absent prices are equal.
TEST(Price, EqualityAndOrdering) {
  // act & assert
  EXPECT_EQ(Price::from_raw(500), Price::from_raw(500));
  EXPECT_NE(Price::from_raw(500), Price::from_raw(501));
  EXPECT_LT(Price::from_raw(5), Price::from_raw(10));
  EXPECT_EQ(Price::none(), Price::none());
}

// Price is backed by a signed 64-bit representation.
static_assert(std::is_same_v<Price::Rep, std::int64_t>);

// Fixed-ASCII fields have their exact on-wire footprint.
static_assert(sizeof(Stock) == 8);
static_assert(sizeof(Mpid) == 4);

namespace {
constexpr Stock stock_from(std::string_view s) {
  Stock st;
  st.data.fill(' ');
  for (std::size_t i = 0; i < s.size() && i < 8; ++i) {
    st.data[i] = s[i];
  }
  return st;
}
} // namespace

// view() always spans the full fixed width regardless of content.
TEST(FixedAscii, ViewIsExactlyNChars) {
  // act & assert
  EXPECT_EQ(stock_from("AAPL").view().size(), 8u);
  EXPECT_EQ(stock_from("").view().size(), 8u);
  Mpid m;
  m.data.fill(' ');
  EXPECT_EQ(m.view().size(), 4u);
}

// A field filling the full width trims to itself with nothing stripped.
TEST(FixedAscii, TrimmedNoPadding) {
  // arrange
  Stock s = stock_from("ABCDEFGH");
  // act & assert
  EXPECT_EQ(s.trimmed(), "ABCDEFGH");
  EXPECT_EQ(s.trimmed().size(), 8u);
}

// trimmed() strips trailing padding spaces.
TEST(FixedAscii, TrimmedStripsTrailingSpaces) {
  // act & assert
  EXPECT_EQ(stock_from("AAPL").trimmed(), "AAPL");
  EXPECT_EQ(stock_from("AAPL").trimmed().size(), 4u);
}

// An all-spaces field trims to empty.
TEST(FixedAscii, TrimmedAllSpacesIsEmpty) {
  // arrange
  Stock s;
  s.data.fill(' ');
  // act & assert
  EXPECT_TRUE(s.trimmed().empty());
}

// trimmed() strips only trailing spaces and keeps embedded ones.
TEST(FixedAscii, TrimmedKeepsEmbeddedSpace) {
  // arrange
  Stock s = stock_from("A B");
  // act & assert
  EXPECT_EQ(s.trimmed(), "A B");
  EXPECT_EQ(s.trimmed().size(), 3u);
}

// Equality compares the full stored field, including trailing padding.
TEST(FixedAscii, Equality) {
  // act & assert
  EXPECT_EQ(stock_from("AAPL"), stock_from("AAPL"));
  EXPECT_NE(stock_from("AAPL"), stock_from("MSFT"));
  // Trailing padding is part of the stored value; only trimmed() ignores it.
  EXPECT_NE(stock_from("AAPL"), stock_from("AAPLX"));
}

// Side is a char-backed enum whose codes match the protocol's ASCII values.
static_assert(std::is_same_v<std::underlying_type_t<Side>, char>);

static_assert(static_cast<char>(Side::Buy) == 'B');
static_assert(static_cast<char>(Side::Sell) == 'S');

// SystemEventCode values map to their ITCH ASCII codes.
static_assert(static_cast<char>(SystemEventCode::StartOfMessages) == 'O');
static_assert(static_cast<char>(SystemEventCode::StartOfSystemHours) == 'S');
static_assert(static_cast<char>(SystemEventCode::StartOfMarketHours) == 'Q');
static_assert(static_cast<char>(SystemEventCode::EndOfMarketHours) == 'M');
static_assert(static_cast<char>(SystemEventCode::EndOfSystemHours) == 'E');
static_assert(static_cast<char>(SystemEventCode::EndOfMessages) == 'C');

// TradingState values map to their ITCH ASCII codes.
static_assert(static_cast<char>(TradingState::Halted) == 'H');
static_assert(static_cast<char>(TradingState::Paused) == 'P');
static_assert(static_cast<char>(TradingState::QuotationOnly) == 'Q');
static_assert(static_cast<char>(TradingState::Trading) == 'T');

// ImbalanceDirection values map to their ITCH ASCII codes.
static_assert(static_cast<char>(ImbalanceDirection::BuyImbalance) == 'B');
static_assert(static_cast<char>(ImbalanceDirection::SellImbalance) == 'S');
static_assert(static_cast<char>(ImbalanceDirection::NoImbalance) == 'N');
static_assert(static_cast<char>(ImbalanceDirection::InsufficientOrders) == 'O');
static_assert(static_cast<char>(ImbalanceDirection::Paused) == 'P');

// CrossType values map to their ITCH ASCII codes.
static_assert(static_cast<char>(CrossType::Opening) == 'O');
static_assert(static_cast<char>(CrossType::Closing) == 'C');
static_assert(static_cast<char>(CrossType::Halted) == 'H');
static_assert(static_cast<char>(CrossType::ExtendedTradingClose) == 'A');

// PriceVariationIndicator values map to their ITCH ASCII codes.
static_assert(static_cast<char>(PriceVariationIndicator::LessThanOnePct) ==
              'L');
static_assert(static_cast<char>(PriceVariationIndicator::OneToTwoPct) == '1');
static_assert(static_cast<char>(PriceVariationIndicator::NineToTenPct) == '9');
static_assert(static_cast<char>(PriceVariationIndicator::TenToTwentyPct) ==
              'A');
static_assert(static_cast<char>(PriceVariationIndicator::ThirtyPctOrGreater) ==
              'C');
static_assert(static_cast<char>(PriceVariationIndicator::CannotBeCalculated) ==
              ' ');

// Printable values map to their ITCH ASCII codes.
static_assert(static_cast<char>(Printable::No) == 'N');
static_assert(static_cast<char>(Printable::Yes) == 'Y');

// Enum underlying values cast back to the expected ASCII codes at runtime.
TEST(Enums, UnderlyingCodesAreAscii) {
  // act & assert
  EXPECT_EQ(static_cast<char>(Side::Buy), 'B');
  EXPECT_EQ(static_cast<char>(PriceVariationIndicator::CannotBeCalculated),
            ' ');
}

// EventHeader equality requires all three fields to match; differing in any one
// makes headers unequal.
TEST(EventHeader, EqualityAndInequality) {
  // arrange
  EventHeader a{ExchangeTimestamp{1000}, StockLocate{7}, TrackingNumber{3}};
  EventHeader b{ExchangeTimestamp{1000}, StockLocate{7}, TrackingNumber{3}};
  // act & assert
  EXPECT_EQ(a, b);

  EventHeader diff_ts{ExchangeTimestamp{1001}, StockLocate{7},
                      TrackingNumber{3}};
  EventHeader diff_locate{ExchangeTimestamp{1000}, StockLocate{8},
                          TrackingNumber{3}};
  EventHeader diff_track{ExchangeTimestamp{1000}, StockLocate{7},
                         TrackingNumber{4}};
  EXPECT_NE(a, diff_ts);
  EXPECT_NE(a, diff_locate);
  EXPECT_NE(a, diff_track);
}

// SystemEvent bodies compare equal only when their event code matches.
TEST(Bodies, SystemEvent) {
  // act & assert
  SystemEvent a{SystemEventCode::StartOfMarketHours};
  EXPECT_EQ(a, (SystemEvent{SystemEventCode::StartOfMarketHours}));
  EXPECT_NE(a, (SystemEvent{SystemEventCode::EndOfMarketHours}));
}

// StockDirectory equality is field-wise; changing any member makes bodies
// unequal.
TEST(Bodies, StockDirectory) {
  // arrange
  StockDirectory a{stock_from("AAPL"),
                   'Q',
                   'N',
                   100,
                   'N',
                   'C',
                   {'A', 'B'},
                   'P',
                   'N',
                   'N',
                   '1',
                   'N',
                   0,
                   'N'};
  // act & assert
  StockDirectory b = a;
  EXPECT_EQ(a, b);

  b.round_lot_size = 200;
  EXPECT_NE(a, b);

  StockDirectory c = a;
  c.stock = stock_from("MSFT");
  EXPECT_NE(a, c);

  StockDirectory d = a;
  d.issue_sub_type = {'C', 'D'};
  EXPECT_NE(a, d);
}

// AddOrder equality is field-wise; side or price differences make it unequal.
TEST(Bodies, AddOrder) {
  // arrange & act
  AddOrder a{OrderRef{42}, Side::Buy, Shares{100}, stock_from("AAPL"),
             Price::from_raw(150'0000)};
  // assert
  EXPECT_EQ(a, (AddOrder{OrderRef{42}, Side::Buy, Shares{100},
                         stock_from("AAPL"), Price::from_raw(150'0000)}));

  AddOrder diff_side = a;
  diff_side.side = Side::Sell;
  EXPECT_NE(a, diff_side);

  AddOrder diff_price = a;
  diff_price.price = Price::from_raw(150'0001);
  EXPECT_NE(a, diff_price);
}

// AddOrderWithMpid equality includes the attribution field.
TEST(Bodies, AddOrderWithMpid) {
  // arrange
  Mpid mpid;
  mpid.data = {'N', 'S', 'D', 'Q'};
  AddOrderWithMpid a{OrderRef{42},
                     Side::Sell,
                     Shares{50},
                     stock_from("AAPL"),
                     Price::from_raw(99'0000),
                     mpid};
  // act & assert
  AddOrderWithMpid b = a;
  EXPECT_EQ(a, b);

  b.attribution.data = {'X', 'X', 'X', 'X'};
  EXPECT_NE(a, b);
}

// OrderExecuted equality depends on shares and match number.
TEST(Bodies, OrderExecuted) {
  // arrange & act
  OrderExecuted a{OrderRef{42}, Shares{10}, MatchNumber{900}};
  // assert
  EXPECT_EQ(a, (OrderExecuted{OrderRef{42}, Shares{10}, MatchNumber{900}}));
  EXPECT_NE(a, (OrderExecuted{OrderRef{42}, Shares{11}, MatchNumber{900}}));
  EXPECT_NE(a, (OrderExecuted{OrderRef{42}, Shares{10}, MatchNumber{901}}));
}

// OrderExecutedWithPrice equality includes the printable flag and price,
// including an absent execution price.
TEST(Bodies, OrderExecutedWithPrice) {
  // arrange
  OrderExecutedWithPrice a{OrderRef{42}, Shares{10}, MatchNumber{900},
                           Printable::Yes, Price::from_raw(150'0000)};
  // act & assert
  OrderExecutedWithPrice b = a;
  EXPECT_EQ(a, b);

  b.printable = Printable::No;
  EXPECT_NE(a, b);

  OrderExecutedWithPrice c = a;
  c.execution_price = Price::none();
  EXPECT_NE(a, c);
}

// OrderCancel equality depends on the canceled share count.
TEST(Bodies, OrderCancel) {
  // act & assert
  OrderCancel a{OrderRef{42}, Shares{25}};
  EXPECT_EQ(a, (OrderCancel{OrderRef{42}, Shares{25}}));
  EXPECT_NE(a, (OrderCancel{OrderRef{42}, Shares{26}}));
}

// OrderDelete equality depends on the order reference.
TEST(Bodies, OrderDelete) {
  // act & assert
  OrderDelete a{OrderRef{42}};
  EXPECT_EQ(a, (OrderDelete{OrderRef{42}}));
  EXPECT_NE(a, (OrderDelete{OrderRef{43}}));
}

// OrderReplace equality includes the new order reference.
TEST(Bodies, OrderReplace) {
  // arrange
  OrderReplace a{OrderRef{42}, OrderRef{43}, Shares{100},
                 Price::from_raw(150'0000)};
  // act & assert
  OrderReplace b = a;
  EXPECT_EQ(a, b);

  b.new_order_ref = OrderRef{44};
  EXPECT_NE(a, b);
}

// Trade equality includes the match number.
TEST(Bodies, Trade) {
  // arrange
  Trade a{OrderRef{0},
          Side::Buy,
          Shares{100},
          stock_from("AAPL"),
          Price::from_raw(150'0000),
          MatchNumber{777}};
  // act & assert
  Trade b = a;
  EXPECT_EQ(a, b);

  b.match_number = MatchNumber{778};
  EXPECT_NE(a, b);
}

// CrossTrade equality includes cross type and share count.
TEST(Bodies, CrossTrade) {
  // arrange
  CrossTrade a{CrossShares{1'000'000}, stock_from("AAPL"),
               Price::from_raw(150'0000), MatchNumber{1}, CrossType::Opening};
  // act & assert
  CrossTrade b = a;
  EXPECT_EQ(a, b);

  b.cross_type = CrossType::Closing;
  EXPECT_NE(a, b);

  CrossTrade c = a;
  c.shares = CrossShares{2'000'000};
  EXPECT_NE(a, c);
}

// BrokenTrade equality depends on the match number.
TEST(Bodies, BrokenTrade) {
  // act & assert
  BrokenTrade a{MatchNumber{900}};
  EXPECT_EQ(a, (BrokenTrade{MatchNumber{900}}));
  EXPECT_NE(a, (BrokenTrade{MatchNumber{901}}));
}

// StockTradingAction equality includes trading state and reason code.
TEST(Bodies, StockTradingAction) {
  // arrange
  StockTradingAction a{
      stock_from("AAPL"), TradingState::Trading, ' ', {'T', '1', ' ', ' '}};
  // act & assert
  StockTradingAction b = a;
  EXPECT_EQ(a, b);

  b.trading_state = TradingState::Halted;
  EXPECT_NE(a, b);

  StockTradingAction c = a;
  c.reason = {'L', 'U', 'D', 'P'};
  EXPECT_NE(a, c);
}

// Noii equality is field-wise, including imbalance direction, an absent far
// price and the price-variation indicator.
TEST(Bodies, Noii) {
  // arrange
  Noii a{CrossShares{1000},
         CrossShares{200},
         ImbalanceDirection::BuyImbalance,
         stock_from("AAPL"),
         Price::from_raw(150'0000),
         Price::from_raw(150'0100),
         Price::from_raw(150'0050),
         CrossType::Opening,
         PriceVariationIndicator::LessThanOnePct};
  // act & assert
  Noii b = a;
  EXPECT_EQ(a, b);

  b.imbalance_direction = ImbalanceDirection::SellImbalance;
  EXPECT_NE(a, b);

  Noii c = a;
  c.far_price = Price::none();
  EXPECT_NE(a, c);

  Noii d = a;
  d.price_variation_indicator = PriceVariationIndicator::CannotBeCalculated;
  EXPECT_NE(a, d);
}

// Event's body variant holds all 14 message alternatives and Event has value
// (copy) semantics.
static_assert(std::variant_size_v<decltype(Event::body)> == 14);
static_assert(std::is_copy_constructible_v<Event>);
static_assert(std::is_copy_assignable_v<Event>);

// A default-constructed Event holds the first alternative, SystemEvent.
TEST(Event, DefaultBodyIsSystemEvent) {
  // act & assert
  Event e;
  EXPECT_EQ(e.body.index(), 0u);
  EXPECT_TRUE(std::holds_alternative<SystemEvent>(e.body));
}

// Each variant alternative sits at its declaration-order index, and visiting an
// Event dispatches to that same alternative.
TEST(Event, HoldsEachAlternativeAndVisits) {
  // arrange: one Event per alternative, in declaration order.
  const EventHeader h{ExchangeTimestamp{1}, StockLocate{1}, TrackingNumber{1}};
  std::array<Event, 14> events{
      Event{h, SystemEvent{}},        Event{h, StockDirectory{}},
      Event{h, AddOrder{}},           Event{h, AddOrderWithMpid{}},
      Event{h, OrderExecuted{}},      Event{h, OrderExecutedWithPrice{}},
      Event{h, OrderCancel{}},        Event{h, OrderDelete{}},
      Event{h, OrderReplace{}},       Event{h, Trade{}},
      Event{h, CrossTrade{}},         Event{h, BrokenTrade{}},
      Event{h, StockTradingAction{}}, Event{h, Noii{}},
  };

  // act & assert
  for (std::size_t i = 0; i < events.size(); ++i) {
    EXPECT_EQ(events[i].body.index(), i);
    const std::size_t visited = std::visit(
        [&](const auto&) { return events[i].body.index(); }, events[i].body);
    EXPECT_EQ(visited, i);
  }
}

// Copying an Event deep-copies its body, so mutating the copy leaves the
// original unchanged.
TEST(Event, CopyHasValueSemantics) {
  // arrange
  Event original{{ExchangeTimestamp{1000}, StockLocate{7}, TrackingNumber{3}},
                 AddOrder{OrderRef{42}, Side::Buy, Shares{100},
                          stock_from("AAPL"), Price::from_raw(150'0000)}};
  // act
  Event copy = original;
  EXPECT_EQ(copy, original);

  std::get<AddOrder>(copy.body).shares = Shares{200};
  // assert
  EXPECT_NE(copy, original);
  EXPECT_EQ(std::get<AddOrder>(original.body).shares, Shares{100});
}

// std::get on the body returns exactly the stored alternative value.
TEST(Event, GetRoundTripsStoredValue) {
  // arrange
  const AddOrder stored{OrderRef{42}, Side::Sell, Shares{100},
                        stock_from("MSFT"), Price::from_raw(99'0000)};
  Event e{{ExchangeTimestamp{5}, StockLocate{2}, TrackingNumber{0}}, stored};
  // act & assert
  EXPECT_EQ(std::get<AddOrder>(e.body), stored);
}

// Event equality compares both header and body, including the active
// alternative.
TEST(Event, EqualityComparesHeaderAndBody) {
  // arrange
  const EventHeader h{ExchangeTimestamp{1}, StockLocate{1}, TrackingNumber{1}};
  Event a{h, OrderDelete{OrderRef{1}}};
  Event b{h, OrderDelete{OrderRef{1}}};
  // act & assert
  EXPECT_EQ(a, b);

  Event diff_header{{ExchangeTimestamp{2}, StockLocate{1}, TrackingNumber{1}},
                    OrderDelete{OrderRef{1}}};
  EXPECT_NE(a, diff_header);

  Event diff_body{h, OrderDelete{OrderRef{2}}};
  EXPECT_NE(a, diff_body);

  Event diff_alt{h, OrderCancel{OrderRef{1}, Shares{0}}};
  EXPECT_NE(a, diff_alt);
}

} // namespace
