#pragma once

#include "exchange/Order.hpp"
#include "exchange/Trade.hpp"
#include "exchange/SubmissionResult.hpp"
#include <cstddef>
#include <optional>
#include <vector>
#include <algorithm>

namespace exchange
{

class OrderBook
{
public:
    [[nodiscard]] bool addOrder(const Order& order);

    [[nodiscard]] std::optional<Order> findOrder(OrderId id) const;

    [[nodiscard]] std::size_t bidCount() const;
    [[nodiscard]] std::size_t askCount() const;

    [[nodiscard]] std::optional<PriceTicks> bestBid() const;
    [[nodiscard]] std::optional<PriceTicks> bestAsk() const;

    // Get order ID of best bid and best ask
    [[nodiscard]] std::optional<OrderId> bestBidOrderId() const;
    [[nodiscard]] std::optional<OrderId> bestAskOrderId() const;

    [[nodiscard]] std::optional<Trade> tryExecuteFullMatch(const Order& incoming); 

    [[nodiscard]] SubmissionResult submitOrder(const Order& incoming);

    [[nodiscard]] const std::vector<Order>& getBids() const noexcept
    {
        return bids_;
    }

    [[nodiscard]] const std::vector<Order>& getAsks() const noexcept
    {
        return asks_;
    }

    [[nodiscard]] bool cancelOrder(OrderId id);

private:
    std::vector<Order> bids_;
    std::vector<Order> asks_;
    
    [[nodiscard]] bool containsOrderId(OrderId id) const;

    void matchBuyOrder(
        const Order& incoming,
        Quantity& remaining_quantity,
        SubmissionResult& SubmissionResult
    );

    void matchSellOrder(
        const Order& incoming,
        Quantity& remaining_quantity,
        SubmissionResult& SubmissionResult
    );

    [[nodiscard]] bool checkInvariants() const;
};

} // namespace exchange
