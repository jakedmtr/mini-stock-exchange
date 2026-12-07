// Defines the order representation, trading units, and order utilities.
#pragma once

#include <cstdint>

namespace exchange
{

using OrderId = std::uint64_t;
// Represents prices in integer ticks, where one tick equals $0.01.
using PriceTicks = std::int64_t;
using Quantity = std::int64_t;

enum class Side
{
    Buy,
    Sell
};

// Represents a buy or sell order with a specified price and quantity.
struct Order
{
    OrderId id;
    Side side;
    PriceTicks price_ticks;
    Quantity quantity;
};

// Returns whether `order` satisfies the order validation rules.
[[nodiscard]] bool isValid(const Order& order);

// Returns the total notional value of `order` in ticks
// (price per unit multiplied by quantity).
[[nodiscard]] PriceTicks calculateNotional(const Order& order);

} // namespace exchange
