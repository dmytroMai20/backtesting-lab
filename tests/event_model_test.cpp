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

// --- StrongInteger -----------------------------------------------------------

TEST(StrongInteger, StoresAndRetrievesValue) {
  Shares s{100};
  EXPECT_EQ(s.value, 100u);

  OrderRef r{0xDEADBEEF};
  EXPECT_EQ(r.value, 0xDEADBEEFu);

  ExchangeTimestamp ts{34'200'000'000'000};
  EXPECT_EQ(ts.value, 34'200'000'000'000u);
}

TEST(StrongInteger, EqualityAndOrdering) {
  EXPECT_EQ(Shares{5}, Shares{5});
  EXPECT_NE(Shares{5}, Shares{6});

  EXPECT_LT(Shares{1}, Shares{2});
  EXPECT_GT(Shares{2}, Shares{1});
  EXPECT_LE(Shares{2}, Shares{2});
  EXPECT_GE(Shares{2}, Shares{2});

  EXPECT_EQ((Shares{1} <=> Shares{2}), std::strong_ordering::less);
  EXPECT_EQ((Shares{2} <=> Shares{2}), std::strong_ordering::equal);
}

// Distinct tags make distinct types: the whole point of the strong wrapper.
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

// --- Price -------------------------------------------------------------------

TEST(Price, DefaultIsAbsent) {
  Price p;
  EXPECT_FALSE(p.has_value());
  EXPECT_FALSE(Price::none().has_value());
}

TEST(Price, FromRawHasValueAndRoundTrips) {
  Price p = Price::from_raw(123'4500);
  EXPECT_TRUE(p.has_value());
  EXPECT_EQ(p.raw(), 123'4500);

  Price zero = Price::from_raw(0);
  EXPECT_TRUE(zero.has_value());
  EXPECT_EQ(zero.raw(), 0);
}

// Absence must be distinct from a present price of zero.
TEST(Price, NoneIsDistinctFromZero) {
  EXPECT_NE(Price::none(), Price::from_raw(0));
  EXPECT_FALSE(Price::none() == Price::from_raw(0));
}

TEST(Price, EqualityAndOrdering) {
  EXPECT_EQ(Price::from_raw(500), Price::from_raw(500));
  EXPECT_NE(Price::from_raw(500), Price::from_raw(501));
  EXPECT_LT(Price::from_raw(5), Price::from_raw(10));
  EXPECT_EQ(Price::none(), Price::none());
}

static_assert(std::is_same_v<Price::Rep, std::int64_t>);

// --- FixedAscii / Stock / Mpid ----------------------------------------------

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

TEST(FixedAscii, ViewIsExactlyNChars) {
  EXPECT_EQ(stock_from("AAPL").view().size(), 8u);
  EXPECT_EQ(stock_from("").view().size(), 8u);
  Mpid m;
  m.data.fill(' ');
  EXPECT_EQ(m.view().size(), 4u);
}

TEST(FixedAscii, TrimmedNoPadding) {
  Stock s = stock_from("ABCDEFGH"); // fills all 8 slots, no trailing space
  EXPECT_EQ(s.trimmed(), "ABCDEFGH");
  EXPECT_EQ(s.trimmed().size(), 8u);
}

TEST(FixedAscii, TrimmedStripsTrailingSpaces) {
  EXPECT_EQ(stock_from("AAPL").trimmed(), "AAPL");
  EXPECT_EQ(stock_from("AAPL").trimmed().size(), 4u);
}

TEST(FixedAscii, TrimmedAllSpacesIsEmpty) {
  Stock s;
  s.data.fill(' ');
  EXPECT_TRUE(s.trimmed().empty());
}

TEST(FixedAscii, TrimmedKeepsEmbeddedSpace) {
  Stock s = stock_from("A B"); // "A B     "
  EXPECT_EQ(s.trimmed(), "A B");
  EXPECT_EQ(s.trimmed().size(), 3u);
}

TEST(FixedAscii, Equality) {
  EXPECT_EQ(stock_from("AAPL"), stock_from("AAPL"));
  EXPECT_NE(stock_from("AAPL"), stock_from("MSFT"));
  // Trailing padding is part of the stored value; only trimmed() ignores it.
  EXPECT_NE(stock_from("AAPL"), stock_from("AAPLX"));
}

// --- Enums: underlying char must equal the ITCH ASCII code -------------------

static_assert(std::is_same_v<std::underlying_type_t<Side>, char>);

static_assert(static_cast<char>(Side::Buy) == 'B');
static_assert(static_cast<char>(Side::Sell) == 'S');

static_assert(static_cast<char>(SystemEventCode::StartOfMessages) == 'O');
static_assert(static_cast<char>(SystemEventCode::StartOfSystemHours) == 'S');
static_assert(static_cast<char>(SystemEventCode::StartOfMarketHours) == 'Q');
static_assert(static_cast<char>(SystemEventCode::EndOfMarketHours) == 'M');
static_assert(static_cast<char>(SystemEventCode::EndOfSystemHours) == 'E');
static_assert(static_cast<char>(SystemEventCode::EndOfMessages) == 'C');

static_assert(static_cast<char>(TradingState::Halted) == 'H');
static_assert(static_cast<char>(TradingState::Paused) == 'P');
static_assert(static_cast<char>(TradingState::QuotationOnly) == 'Q');
static_assert(static_cast<char>(TradingState::Trading) == 'T');

static_assert(static_cast<char>(ImbalanceDirection::BuyImbalance) == 'B');
static_assert(static_cast<char>(ImbalanceDirection::SellImbalance) == 'S');
static_assert(static_cast<char>(ImbalanceDirection::NoImbalance) == 'N');
static_assert(static_cast<char>(ImbalanceDirection::InsufficientOrders) == 'O');
static_assert(static_cast<char>(ImbalanceDirection::Paused) == 'P');

static_assert(static_cast<char>(CrossType::Opening) == 'O');
static_assert(static_cast<char>(CrossType::Closing) == 'C');
static_assert(static_cast<char>(CrossType::Halted) == 'H');
static_assert(static_cast<char>(CrossType::ExtendedTradingClose) == 'A');

static_assert(static_cast<char>(PriceVariationIndicator::LessThanOnePct) ==
              'L');
static_assert(static_cast<char>(PriceVariationIndicator::OneToTwoPct) == '1');
static_assert(static_cast<char>(PriceVariationIndicator::NineToTenPct) == '9');
static_assert(static_cast<char>(PriceVariationIndicator::TenToTwentyPct) ==
              'A');
static_assert(static_cast<char>(PriceVariationIndicator::ThirtyPctOrGreater) ==
              'C');
// The sentinel: <Space> means "cannot be calculated".
static_assert(static_cast<char>(PriceVariationIndicator::CannotBeCalculated) ==
              ' ');

static_assert(static_cast<char>(Printable::No) == 'N');
static_assert(static_cast<char>(Printable::Yes) == 'Y');

// A runtime touch so the enum coverage shows as an executed test too.
TEST(Enums, UnderlyingCodesAreAscii) {
  EXPECT_EQ(static_cast<char>(Side::Buy), 'B');
  EXPECT_EQ(static_cast<char>(PriceVariationIndicator::CannotBeCalculated),
            ' ');
}

// --- EventHeader -------------------------------------------------------------

TEST(EventHeader, EqualityAndInequality) {
  EventHeader a{ExchangeTimestamp{1000}, StockLocate{7}, TrackingNumber{3}};
  EventHeader b{ExchangeTimestamp{1000}, StockLocate{7}, TrackingNumber{3}};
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

// --- Body structs: value construction + equality/inequality ------------------

TEST(Bodies, SystemEvent) {
  SystemEvent a{SystemEventCode::StartOfMarketHours};
  EXPECT_EQ(a, (SystemEvent{SystemEventCode::StartOfMarketHours}));
  EXPECT_NE(a, (SystemEvent{SystemEventCode::EndOfMarketHours}));
}

TEST(Bodies, StockDirectory) {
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

TEST(Bodies, AddOrder) {
  AddOrder a{OrderRef{42}, Side::Buy, Shares{100}, stock_from("AAPL"),
             Price::from_raw(150'0000)};
  EXPECT_EQ(a, (AddOrder{OrderRef{42}, Side::Buy, Shares{100},
                         stock_from("AAPL"), Price::from_raw(150'0000)}));

  AddOrder diff_side = a;
  diff_side.side = Side::Sell;
  EXPECT_NE(a, diff_side);

  AddOrder diff_price = a;
  diff_price.price = Price::from_raw(150'0001);
  EXPECT_NE(a, diff_price);
}

TEST(Bodies, AddOrderWithMpid) {
  Mpid mpid;
  mpid.data = {'N', 'S', 'D', 'Q'};
  AddOrderWithMpid a{OrderRef{42},
                     Side::Sell,
                     Shares{50},
                     stock_from("AAPL"),
                     Price::from_raw(99'0000),
                     mpid};
  AddOrderWithMpid b = a;
  EXPECT_EQ(a, b);

  b.attribution.data = {'X', 'X', 'X', 'X'};
  EXPECT_NE(a, b);
}

TEST(Bodies, OrderExecuted) {
  OrderExecuted a{OrderRef{42}, Shares{10}, MatchNumber{900}};
  EXPECT_EQ(a, (OrderExecuted{OrderRef{42}, Shares{10}, MatchNumber{900}}));
  EXPECT_NE(a, (OrderExecuted{OrderRef{42}, Shares{11}, MatchNumber{900}}));
  EXPECT_NE(a, (OrderExecuted{OrderRef{42}, Shares{10}, MatchNumber{901}}));
}

TEST(Bodies, OrderExecutedWithPrice) {
  OrderExecutedWithPrice a{OrderRef{42}, Shares{10}, MatchNumber{900},
                           Printable::Yes, Price::from_raw(150'0000)};
  OrderExecutedWithPrice b = a;
  EXPECT_EQ(a, b);

  b.printable = Printable::No;
  EXPECT_NE(a, b);

  OrderExecutedWithPrice c = a;
  c.execution_price = Price::none();
  EXPECT_NE(a, c);
}

TEST(Bodies, OrderCancel) {
  OrderCancel a{OrderRef{42}, Shares{25}};
  EXPECT_EQ(a, (OrderCancel{OrderRef{42}, Shares{25}}));
  EXPECT_NE(a, (OrderCancel{OrderRef{42}, Shares{26}}));
}

TEST(Bodies, OrderDelete) {
  OrderDelete a{OrderRef{42}};
  EXPECT_EQ(a, (OrderDelete{OrderRef{42}}));
  EXPECT_NE(a, (OrderDelete{OrderRef{43}}));
}

TEST(Bodies, OrderReplace) {
  OrderReplace a{OrderRef{42}, OrderRef{43}, Shares{100},
                 Price::from_raw(150'0000)};
  OrderReplace b = a;
  EXPECT_EQ(a, b);

  b.new_order_ref = OrderRef{44};
  EXPECT_NE(a, b);
}

TEST(Bodies, Trade) {
  Trade a{OrderRef{0},
          Side::Buy,
          Shares{100},
          stock_from("AAPL"),
          Price::from_raw(150'0000),
          MatchNumber{777}};
  Trade b = a;
  EXPECT_EQ(a, b);

  b.match_number = MatchNumber{778};
  EXPECT_NE(a, b);
}

TEST(Bodies, CrossTrade) {
  CrossTrade a{CrossShares{1'000'000}, stock_from("AAPL"),
               Price::from_raw(150'0000), MatchNumber{1}, CrossType::Opening};
  CrossTrade b = a;
  EXPECT_EQ(a, b);

  b.cross_type = CrossType::Closing;
  EXPECT_NE(a, b);

  CrossTrade c = a;
  c.shares = CrossShares{2'000'000};
  EXPECT_NE(a, c);
}

TEST(Bodies, BrokenTrade) {
  BrokenTrade a{MatchNumber{900}};
  EXPECT_EQ(a, (BrokenTrade{MatchNumber{900}}));
  EXPECT_NE(a, (BrokenTrade{MatchNumber{901}}));
}

TEST(Bodies, StockTradingAction) {
  StockTradingAction a{
      stock_from("AAPL"), TradingState::Trading, ' ', {'T', '1', ' ', ' '}};
  StockTradingAction b = a;
  EXPECT_EQ(a, b);

  b.trading_state = TradingState::Halted;
  EXPECT_NE(a, b);

  StockTradingAction c = a;
  c.reason = {'L', 'U', 'D', 'P'};
  EXPECT_NE(a, c);
}

TEST(Bodies, Noii) {
  Noii a{CrossShares{1000},
         CrossShares{200},
         ImbalanceDirection::BuyImbalance,
         stock_from("AAPL"),
         Price::from_raw(150'0000),
         Price::from_raw(150'0100),
         Price::from_raw(150'0050),
         CrossType::Opening,
         PriceVariationIndicator::LessThanOnePct};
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

// --- Event envelope ----------------------------------------------------------

static_assert(std::variant_size_v<decltype(Event::body)> == 14);
static_assert(std::is_copy_constructible_v<Event>);
static_assert(std::is_copy_assignable_v<Event>);

TEST(Event, DefaultBodyIsSystemEvent) {
  Event e;
  EXPECT_EQ(e.body.index(), 0u);
  EXPECT_TRUE(std::holds_alternative<SystemEvent>(e.body));
}

TEST(Event, HoldsEachAlternativeAndVisits) {
  // One Event per alternative, in declaration order; visiting returns its
  // index.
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

  for (std::size_t i = 0; i < events.size(); ++i) {
    EXPECT_EQ(events[i].body.index(), i);
    const std::size_t visited = std::visit(
        [&](const auto&) { return events[i].body.index(); }, events[i].body);
    EXPECT_EQ(visited, i);
  }
}

TEST(Event, CopyHasValueSemantics) {
  Event original{{ExchangeTimestamp{1000}, StockLocate{7}, TrackingNumber{3}},
                 AddOrder{OrderRef{42}, Side::Buy, Shares{100},
                          stock_from("AAPL"), Price::from_raw(150'0000)}};
  Event copy = original;
  EXPECT_EQ(copy, original);

  // Mutating the copy must not touch the original.
  std::get<AddOrder>(copy.body).shares = Shares{200};
  EXPECT_NE(copy, original);
  EXPECT_EQ(std::get<AddOrder>(original.body).shares, Shares{100});
}

TEST(Event, GetRoundTripsStoredValue) {
  const AddOrder stored{OrderRef{42}, Side::Sell, Shares{100},
                        stock_from("MSFT"), Price::from_raw(99'0000)};
  Event e{{ExchangeTimestamp{5}, StockLocate{2}, TrackingNumber{0}}, stored};
  EXPECT_EQ(std::get<AddOrder>(e.body), stored);
}

TEST(Event, EqualityComparesHeaderAndBody) {
  const EventHeader h{ExchangeTimestamp{1}, StockLocate{1}, TrackingNumber{1}};
  Event a{h, OrderDelete{OrderRef{1}}};
  Event b{h, OrderDelete{OrderRef{1}}};
  EXPECT_EQ(a, b);

  // Same body, different header.
  Event diff_header{{ExchangeTimestamp{2}, StockLocate{1}, TrackingNumber{1}},
                    OrderDelete{OrderRef{1}}};
  EXPECT_NE(a, diff_header);

  // Same header, different body value.
  Event diff_body{h, OrderDelete{OrderRef{2}}};
  EXPECT_NE(a, diff_body);

  // Same header, different active alternative.
  Event diff_alt{h, OrderCancel{OrderRef{1}, Shares{0}}};
  EXPECT_NE(a, diff_alt);
}

} // namespace
