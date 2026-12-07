#pragma once

#include "exchange/Trade.hpp"
#include <string>

namespace exchange
{

// Associates an executed trade with its stock symbol for the trade history.
struct TradeRecord
{
    std::string symbol;  // Ticker symbol, e.g., "AAPL".
    Trade trade;
};

} // namespace exchange