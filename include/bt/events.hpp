#ifndef BT_EVENTS_HPP
#define BT_EVENTS_HPP

#include <array>
#include <cstdint>
#include <variant>

#include "bt/enums.hpp"
#include "bt/types.hpp"

// Normalised ITCH 5.0 event structs and the Event envelope (ADR-0003). One
// struct per in-scope message body; the common header is held separately in
// Event, not duplicated per body. Offsets/lengths follow
// docs/specs/NQTVITCHSpecification.pdf.
namespace bt {

// Common header present on every message (body starts at wire offset 11).
struct EventHeader {
  ExchangeTimestamp timestamp;
  StockLocate stock_locate;
  TrackingNumber tracking_number;

  friend bool operator==(const EventHeader&, const EventHeader&) = default;
};

// "S" System Event
struct SystemEvent {
  SystemEventCode event_code{};

  friend bool operator==(const SystemEvent&, const SystemEvent&) = default;
};

// "R" Stock Directory
struct StockDirectory {
  Stock stock;
  char market_category{};
  char financial_status_indicator{};
  std::uint32_t round_lot_size{};
  char round_lots_only{};
  char issue_classification{};
  std::array<char, 2> issue_sub_type{};
  char authenticity{};
  char short_sale_threshold_indicator{};
  char ipo_flag{};
  char luld_reference_price_tier{};
  char etp_flag{};
  std::uint32_t etp_leverage_factor{};
  char inverse_indicator{};

  friend bool operator==(const StockDirectory&,
                         const StockDirectory&) = default;
};

// "A" Add Order - No MPID Attribution
struct AddOrder {
  OrderRef order_ref;
  Side side{};
  Shares shares;
  Stock stock;
  Price price;

  friend bool operator==(const AddOrder&, const AddOrder&) = default;
};

// "F" Add Order - MPID Attribution
struct AddOrderWithMpid {
  OrderRef order_ref;
  Side side{};
  Shares shares;
  Stock stock;
  Price price;
  Mpid attribution;

  friend bool operator==(const AddOrderWithMpid&,
                         const AddOrderWithMpid&) = default;
};

// "E" Order Executed
struct OrderExecuted {
  OrderRef order_ref;
  Shares executed_shares;
  MatchNumber match_number;

  friend bool operator==(const OrderExecuted&, const OrderExecuted&) = default;
};

// "C" Order Executed With Price
struct OrderExecutedWithPrice {
  OrderRef order_ref;
  Shares executed_shares;
  MatchNumber match_number;
  Printable printable{};
  Price execution_price;

  friend bool operator==(const OrderExecutedWithPrice&,
                         const OrderExecutedWithPrice&) = default;
};

// "X" Order Cancel
struct OrderCancel {
  OrderRef order_ref;
  Shares cancelled_shares;

  friend bool operator==(const OrderCancel&, const OrderCancel&) = default;
};

// "D" Order Delete
struct OrderDelete {
  OrderRef order_ref;

  friend bool operator==(const OrderDelete&, const OrderDelete&) = default;
};

// "U" Order Replace
struct OrderReplace {
  OrderRef original_order_ref;
  OrderRef new_order_ref;
  Shares shares;
  Price price;

  friend bool operator==(const OrderReplace&, const OrderReplace&) = default;
};

// "P" Trade (Non-Cross)
struct Trade {
  OrderRef order_ref;
  Side side{};
  Shares shares;
  Stock stock;
  Price price;
  MatchNumber match_number;

  friend bool operator==(const Trade&, const Trade&) = default;
};

// "Q" Cross Trade
struct CrossTrade {
  CrossShares shares;
  Stock stock;
  Price cross_price;
  MatchNumber match_number;
  CrossType cross_type{};

  friend bool operator==(const CrossTrade&, const CrossTrade&) = default;
};

// "B" Broken Trade
struct BrokenTrade {
  MatchNumber match_number;

  friend bool operator==(const BrokenTrade&, const BrokenTrade&) = default;
};

// "H" Stock Trading Action (fully normalised)
struct StockTradingAction {
  Stock stock;
  TradingState trading_state{};
  char reserved{};
  std::array<char, 4> reason{};

  friend bool operator==(const StockTradingAction&,
                         const StockTradingAction&) = default;
};

// "I" NOII (fully normalised)
struct Noii {
  CrossShares paired_shares;
  CrossShares imbalance_shares;
  ImbalanceDirection imbalance_direction{};
  Stock stock;
  Price far_price;
  Price near_price;
  Price current_reference_price;
  CrossType cross_type{};
  PriceVariationIndicator price_variation_indicator{};

  friend bool operator==(const Noii&, const Noii&) = default;
};

// Normalised event: common header plus a typed body (one variant alternative
// per in-scope message). Self-contained value; safely outlives the byte buffer.
struct Event {
  EventHeader header;
  std::variant<SystemEvent, StockDirectory, AddOrder, AddOrderWithMpid,
               OrderExecuted, OrderExecutedWithPrice, OrderCancel, OrderDelete,
               OrderReplace, Trade, CrossTrade, BrokenTrade, StockTradingAction,
               Noii>
      body;

  friend bool operator==(const Event&, const Event&) = default;
};

} // namespace bt

#endif // BT_EVENTS_HPP
