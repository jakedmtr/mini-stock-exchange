#pragma once

#include "exchange/Order.hpp"

namespace exchange
{

// Represents a single execution between a buy order and a sell order.
struct Trade
{
    OrderId buy_order_id;
    OrderId sell_order_id;
    PriceTicks price_ticks;  // Execution price per unit, in ticks.
    Quantity quantity;  // Quantity executed in this trade.
};

} // namespace exchange