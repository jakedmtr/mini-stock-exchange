#pragma once

#include "exchange/Order.hpp"
#include <cstddef>
#include <optional>
#include <vector>

namespace exchange
{

class OrderBook
{
public:
    [[nodiscard]] bool addOrder(const Order& order);

    [[nodiscard]] std::size_t bidCount() const;
    [[nodiscard]] std::size_t askCount() const;

    [[nodiscard]] std::optional<PriceTicks> bestBid() const;
    [[nodiscard]] std::optional<PriceTicks> bestAsk() const;

private:
    std::vector<Order> bids_;
    std::vector<Order> asks_;
};

} // namespace exchange
