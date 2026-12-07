#include "exchange/OrderBook.hpp"
#include "exchange/Trade.hpp"
#include <stdexcept>
#include <algorithm>
#include <unordered_set>
#include <cassert>
#include <iostream>

using std::cout;

namespace exchange
{

// Search both vectors without a separate order-ID index.
bool OrderBook::containsOrderId(OrderId id) const
{
    for (const Order& order : bids_)
    {
        if (order.id == id)
        {
        return true;
        }
    }

    for (const Order& order : asks_)
    {
        if (order.id == id)
        {
        return true;
        }
    }

    return false;
 
}

std::optional<Order> OrderBook::findOrder(OrderId id) const
{
    // Check existence first; a successful lookup then scans the book again.
    if (!containsOrderId(id))
    {
        return std::nullopt;
    }
    else
    {
        for (const Order& order : bids_)
        {
            if (order.id == id)
            {
            return order;
            }
        }

        for (const Order& order : asks_)
        {
            if (order.id == id)
            {
            return order;
            }
        }
    }

    return std::nullopt;
}

bool OrderBook::checkInvariants() const
{
    std::unordered_set<OrderId> seen_ids;

    // Bids must be ordered from highest to lowest price.
    if (!std::is_sorted(
            bids_.begin(),
            bids_.end(),
            [](const Order& a, const Order& b)
            {
                return a.price_ticks > b.price_ticks;
            }))
    {
        return false;
    }

    // Asks must be ordered from lowest to highest price.
    if (!std::is_sorted(
            asks_.begin(),
            asks_.end(),
            [](const Order& a, const Order& b)
            {
                return a.price_ticks < b.price_ticks;
            }))
    {
        return false;
    }

    // Validate resting bids and collect their IDs.
    for (const Order& order : bids_)
    {
        if (!isValid(order))
        {
            return false;
        }

        if (order.side != Side::Buy)
        {
            return false;
        }

        if (!seen_ids.insert(order.id).second)
        {
            return false;
        }
    }

    // Validate resting asks against the same ID set to detect cross-side duplicates.
    for (const Order& order : asks_)
    {
        if (!isValid(order))
        {
            return false;
        }

        if (order.side != Side::Sell)
        {
            return false;
        }

        if (!seen_ids.insert(order.id).second)
        {
            return false;
        }
    }

    return true;
}

void OrderBook::matchBuyOrder(
        const Order& incoming,
        Quantity& order_remaining_quantity,
        SubmissionResult& result)
    {
        // Match the best-priced asks first, in arrival order at each price.
    while (!asks_.empty() && order_remaining_quantity > 0)
    {
        Order& ask = asks_.front();
        if (ask.price_ticks > incoming.price_ticks)
        {
            // All subsequent asks are at least as expensive as this one.
            break;
        }

        Quantity executed_quantity = std::min(
            order_remaining_quantity,
            ask.quantity
        );
        
        // Execute at the resting ask price, not the incoming limit price.
        Trade const new_trade = {
            incoming.id,
            ask.id,
            ask.price_ticks,
            executed_quantity
        };

        result.trades.push_back(new_trade);

        // A partially filled ask stays at the front of the book.
        order_remaining_quantity -= new_trade.quantity;
        ask.quantity -= new_trade.quantity;
        if (ask.quantity == 0)
        {
            asks_.erase(asks_.begin());
        }
    }
    }

void OrderBook::matchSellOrder(
        const Order& incoming,
        Quantity& order_remaining_quantity,
        SubmissionResult& result)
    {
        // Match the best-priced bids first, in arrival order at each price.
    while (!bids_.empty() && order_remaining_quantity > 0)
        {
            Order& bid = bids_.front();
            if (bid.price_ticks < incoming.price_ticks)
            {
                // All subsequent bids are priced at or below this one.
                break;
            }

            Quantity executed_quantity = std::min(
                order_remaining_quantity,
                bid.quantity
            );
            
            // Execute at the resting bid price, not the incoming limit price.
            Trade const new_trade = {
                bid.id,
                incoming.id,
                bid.price_ticks,
                executed_quantity
            };

            result.trades.push_back(new_trade);

            // A partially filled bid stays at the front of the book.
            order_remaining_quantity -= new_trade.quantity;
            bid.quantity -= new_trade.quantity;
            if (bid.quantity == 0)
            {
                bids_.erase(bids_.begin());
            }
        }
    }

bool OrderBook::addOrder(const Order& newOrder)
{
    if (!isValid(newOrder))
    {
        return false;
    }

    if (containsOrderId(newOrder.id))
    {
        return false;
    }

    if (newOrder.side == Side::Buy)
    {  
        bids_.push_back(newOrder);

        // Stable sorting preserves arrival order among bids at the same price.
        std::stable_sort(bids_.begin(), bids_.end(), [](const Order& a, const Order& b)
            {
                return a.price_ticks > b.price_ticks;
            });
    }
    else
    {   
        asks_.push_back(newOrder);

        // Stable sorting preserves arrival order among asks at the same price.
        std::stable_sort(asks_.begin(), asks_.end(), [](const Order& a, const Order& b)
            {
                return a.price_ticks < b.price_ticks;
            });
        
    }

    assert(checkInvariants());

    return true;
}

std::size_t OrderBook::bidCount() const
{
    return bids_.size();
}

std::size_t OrderBook::askCount() const
{
    return asks_.size();
}

std::optional<PriceTicks> OrderBook::bestBid() const
{
    if (bids_.empty())
    {
        return std::nullopt;
    }

    return bids_.front().price_ticks;
}

std::optional<PriceTicks> OrderBook::bestAsk() const
{
    if (asks_.empty())
    {
        return std::nullopt;
    }

    return asks_.front().price_ticks;
}

std::optional<OrderId> OrderBook::bestBidOrderId() const
{
    if (bids_.empty())
    {
        return std::nullopt;
    }

    return bids_.front().id;

}

std::optional<OrderId> OrderBook::bestAskOrderId() const
{
    if (asks_.empty())
    {
        return std::nullopt;
    }    

    return asks_.front().id;

}

std::optional<Trade> OrderBook::tryExecuteFullMatch(const Order& incoming)
{
    if (!isValid(incoming))
    {
        return std::nullopt;
    }

    if (containsOrderId(incoming.id))
    {
        return std::nullopt;
    }

    // This operation only considers the highest-priority opposing order.
    // It requires equal quantities and a compatible price; it neither
    // partially fills orders nor combines multiple resting orders.
    if (incoming.side == Side::Buy)
    {
        if (asks_.size() == 0)
        {
            return std::nullopt;
        }
        else
        {
        if (incoming.price_ticks >= asks_[0].price_ticks &&
            incoming.quantity == asks_[0].quantity)
        {
            const Trade trade{incoming.id, asks_[0].id, asks_[0].price_ticks,
                asks_[0].quantity}; 

            asks_.erase(asks_.begin());
            assert(checkInvariants());
            return trade;
        }
        else
        {
            return std::nullopt;
        }
        }
    }
    else
    {
        if (bids_.size() == 0)
        {
            return std::nullopt;
        }
        else
        {
            if (incoming.price_ticks <= bids_[0].price_ticks &&
                incoming.quantity == bids_[0].quantity)
            {
                const Trade trade{bids_[0].id, incoming.id, bids_[0].price_ticks, incoming.quantity}; 

                bids_.erase(bids_.begin());
                assert(checkInvariants());
                return trade;
            }
            else
            {
                return std::nullopt;
            }
        }
    }
}

SubmissionResult OrderBook::submitOrder(const Order& incoming)
{
    if (!isValid(incoming))
    {
        return {SubmissionStatus::RejectedInvalid, {}, 0};
    }

    if (containsOrderId(incoming.id))
    {
        return {SubmissionStatus::RejectedDuplicate, {}, 0};
    }

    SubmissionResult result{
        SubmissionStatus::Accepted,
        {},
        0
    };
    
    Quantity order_remaining_quantity{incoming.quantity};

    if (incoming.side == Side::Buy)
    {   
        matchBuyOrder(incoming, order_remaining_quantity, result);
    }

    else if (incoming.side == Side::Sell)
    {   
        matchSellOrder(incoming, order_remaining_quantity, result);
    }

    result.resting_quantity = order_remaining_quantity;

    // Rest the unfilled quantity with the original ID, side, and limit price.
    if (order_remaining_quantity > 0)
    {
        const Order remainder{
            incoming.id,
            incoming.side,
            incoming.price_ticks,
            order_remaining_quantity
        };

        // The remainder should pass validation and have an unused ID because
        // the incoming order passed both checks before matching.
        if (!addOrder(remainder))
        {
            throw std::logic_error(
                "Unexpected failure inserting remaining order"
            );
        }
    }

    assert(checkInvariants());
    return result;

}

bool OrderBook::cancelOrder(OrderId id)
{
    // Search by ID because the vectors are sorted by price, not ID.
    auto it = std::find_if(
        bids_.begin(),
        bids_.end(),
        [id](const Order& order)
        {
            return order.id == id;
        }
    );

    if (it != bids_.end())
    {
        bids_.erase(it);
        assert(checkInvariants());
        return true;
    }

    auto it2 = std::find_if(
        asks_.begin(),
        asks_.end(),
        [id](const Order& order)
        {
            return order.id == id;
        }
    );

    if (it2 != asks_.end())
    {
        asks_.erase(it2);
        assert(checkInvariants());
        return true;
    }

    return false;
}



} // namespace exchange
