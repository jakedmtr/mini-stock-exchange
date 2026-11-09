#pragma once

#include "exchange/Order.hpp"

namespace exchange
{

struct Trade
{
    OrderId buy_order_id;
    OrderId sell_order_id;
    PriceTicks price_ticks;
    Quantity quantity;
};

} // namespace exchange