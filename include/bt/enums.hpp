#ifndef BT_ENUMS_HPP
#define BT_ENUMS_HPP

// Scoped enums for the normalised ITCH 5.0 event model. The underlying type is
// char and each non-sentinel enumerator equals the ASCII code on the wire, so
// the raw code is retrievable via the underlying value. `Unknown = 0` is an
// engine sentinel (not a wire code): it makes default construction valid and is
// the decoder's target for an unset or unmapped value, which the validator then
// rejects or counts (ADR-0004).
namespace bt {

// Add Order / Trade buy-sell indicator.
enum class Side : char {
  Unknown = 0,
  Buy = 'B',
  Sell = 'S',
};

// System Event message event codes.
enum class SystemEventCode : char {
  Unknown = 0,
  StartOfMessages = 'O',
  StartOfSystemHours = 'S',
  StartOfMarketHours = 'Q',
  EndOfMarketHours = 'M',
  EndOfSystemHours = 'E',
  EndOfMessages = 'C',
};

// Stock Trading Action trading state.
enum class TradingState : char {
  Unknown = 0,
  Halted = 'H',
  Paused = 'P',
  QuotationOnly = 'Q',
  Trading = 'T',
};

// NOII imbalance direction.
enum class ImbalanceDirection : char {
  Unknown = 0,
  BuyImbalance = 'B',
  SellImbalance = 'S',
  NoImbalance = 'N',
  InsufficientOrders = 'O',
  Paused = 'P',
};

// Cross Trade / NOII cross session. 'A' (Extended Trading Close) occurs in NOII
// only; Cross Trade uses O/C/H.
enum class CrossType : char {
  Unknown = 0,
  Opening = 'O',
  Closing = 'C',
  Halted = 'H',
  ExtendedTradingClose = 'A',
};

// NOII price-variation indicator. <Space> = cannot be calculated.
enum class PriceVariationIndicator : char {
  Unknown = 0,
  LessThanOnePct = 'L',
  OneToTwoPct = '1',
  TwoToThreePct = '2',
  ThreeToFourPct = '3',
  FourToFivePct = '4',
  FiveToSixPct = '5',
  SixToSevenPct = '6',
  SevenToEightPct = '7',
  EightToNinePct = '8',
  NineToTenPct = '9',
  TenToTwentyPct = 'A',
  TwentyToThirtyPct = 'B',
  ThirtyPctOrGreater = 'C',
  CannotBeCalculated = ' ',
};

// Order Executed With Price printable flag.
enum class Printable : char {
  Unknown = 0,
  No = 'N',
  Yes = 'Y',
};

} // namespace bt

#endif // BT_ENUMS_HPP
