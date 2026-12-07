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

// Maintains the resting buy and sell orders for a single stock.
// Supports order lookup, cancellation, and trade execution.
class OrderBook
{
public:
    // Attempts to insert `order` into the book. Returns whether insertion
    // succeeds.
    [[nodiscard]] bool addOrder(const Order& order);

    // Returns a copy of the resting order identified by `id`, or std::nullopt
    // if no such order exists.
    [[nodiscard]] std::optional<Order> findOrder(OrderId id) const;

    // Returns the number of resting buy orders.
    [[nodiscard]] std::size_t bidCount() const;
    // Returns the number of resting sell orders.
    [[nodiscard]] std::size_t askCount() const;

    // Returns the highest resting buy price, or std::nullopt if there are
    // no bids.
    [[nodiscard]] std::optional<PriceTicks> bestBid() const;
    // Returns the lowest resting sell price, or std::nullopt if there are
    // no asks.
    [[nodiscard]] std::optional<PriceTicks> bestAsk() const;

    // Returns the ID of the best bid, or std::nullopt if there are no bids.
    [[nodiscard]] std::optional<OrderId> bestBidOrderId() const;
    // Returns the ID of the best ask, or std::nullopt if there are no asks.
    [[nodiscard]] std::optional<OrderId> bestAskOrderId() const;

    // Attempts to execute a full match for `incoming`. Returns the resulting
    // trade if a full match is executed, or std::nullopt otherwise.
    [[nodiscard]] std::optional<Trade> tryExecuteFullMatch(const Order& incoming); 

    // Processes `incoming` against the book and returns its submission
    // status, resulting trades, and resting quantity.
    [[nodiscard]] SubmissionResult submitOrder(const Order& incoming);

    // Returns a read-only reference to the resting buy orders. The reference
    // must not outlive the order book.
    [[nodiscard]] const std::vector<Order>& getBids() const noexcept
    {
        return bids_;
    }

    // Returns a read-only reference to the resting sell orders. The reference
    // must not outlive the order book.
    [[nodiscard]] const std::vector<Order>& getAsks() const noexcept
    {
        return asks_;
    }

    // Removes the resting order identified by `id`. Returns whether an order
    // was cancelled.
    [[nodiscard]] bool cancelOrder(OrderId id);

private:
    std::vector<Order> bids_;
    std::vector<Order> asks_;
    
    [[nodiscard]] bool containsOrderId(OrderId id) const;

    // Matches an incoming buy order against resting sell orders. Updates
    // `remaining_quantity` and appends executions to the submission result.
    void matchBuyOrder(
        const Order& incoming,
        Quantity& remaining_quantity,
        SubmissionResult& SubmissionResult
    );

    // Matches an incoming sell order against resting buy orders. Updates
    // `remaining_quantity` and appends executions to the submission result.
    void matchSellOrder(
        const Order& incoming,
        Quantity& remaining_quantity,
        SubmissionResult& SubmissionResult
    );

    // Returns whether the book satisfies its internal consistency rules.
    [[nodiscard]] bool checkInvariants() const;
};

} // namespace exchange
