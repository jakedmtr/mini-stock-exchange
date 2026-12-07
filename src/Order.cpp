#include "exchange/Order.hpp"

namespace exchange
{

bool isValid(const Order& order)
{
    // An enum value can be outside the set of named enumerators.
    const bool valid_side =
        order.side == Side::Buy ||
        order.side == Side::Sell;

    return order.id != 0
        && valid_side
        && order.price_ticks > 0
        && order.quantity > 0;
}

PriceTicks calculateNotional(const Order& order)
{
    // Assumes the product fits in PriceTicks.
    return order.price_ticks * order.quantity;
}

} // namespace exchange
