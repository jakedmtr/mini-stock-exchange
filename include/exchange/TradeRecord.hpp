#pragma once

#include "exchange/Trade.hpp"
#include <string>

namespace exchange
{

struct TradeRecord
{
    std::string symbol; // Ticker symbol, e.g. 'AAPL'
    Trade trade; // Trade execution details
};

} // namespace exchange