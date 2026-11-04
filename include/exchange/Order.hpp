#pragma once

#include <cstdint>

namespace exchange
{

using OrderId = std::uint64_t;
using PriceTicks = std::int64_t;
using Quantity = std::int64_t;

enum class Side
{
    Buy,
    Sell
};

struct Order
{
    OrderId id;
    Side side; // buy side or sell side
    PriceTicks price_ticks; // integer price ticks where 1 tick = $0.01
    Quantity quantity;
};

[[nodiscard]] bool isValid(const Order& order);

[[nodiscard]] PriceTicks calculateNotional(const Order& order);

} // namespace exchange
