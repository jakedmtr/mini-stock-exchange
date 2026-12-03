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

bool OrderBook::containsOrderId(OrderId id) const
{
    // ID exists among bids
    for (const Order& order : bids_)
    {
        if (order.id == id)
        {
        return true;
        }
    }

    // ID exists among asks
    for (const Order& order : asks_)
    {
        if (order.id == id)
        {
        return true;
        }
    }

    // ID does not exist
    return false;
 
}

std::optional<Order> OrderBook::findOrder(OrderId id) const
    // Search both sides of the order book and return an independent copy
    // of the matching order, or std::nullopt if it does not exist.
{
    if (!containsOrderId(id))
    {
        return std::nullopt;
    }
    else
    {
        // Search bids
        for (const Order& order : bids_)
        {
            if (order.id == id)
            {
            return order;
            }
        }

        // Search asks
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

    // Check that bid prices are non-increasing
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

    // Check that ask prices are non-decreasing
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

    // Search bids
    for (const Order& order : bids_)
    {
        // Check that each order is valid
        if (!isValid(order))
        {
            return false;
        }

        // Check that each order is buy side
        if (order.side != Side::Buy)
        {
            return false;
        }

        // Check for duplicate IDs
        if (!seen_ids.insert(order.id).second)
        {
            return false;
        }
    }

    // Search asks
    for (const Order& order : asks_)
    {
        // Check that each order is valid
        if (!isValid(order))
        {
            return false;
        }

        // Check that each order is sell side
        if (order.side != Side::Sell)
        {
            return false;
        }

        // Check for duplicate IDs
        if (!seen_ids.insert(order.id).second)
        {
            return false;
        }
    }

    // All invariants are satisfied
    return true;
}

void OrderBook::matchBuyOrder(
        const Order& incoming,
        Quantity& order_remaining_quantity,
        SubmissionResult& result)
    {
    while (!asks_.empty() && order_remaining_quantity > 0)
    {
        Order& ask = asks_.front();
        if (ask.price_ticks > incoming.price_ticks)
        {
            // Stop matching
            break;
        }

        // Calculate executed quantity
        Quantity executed_quantity = std::min(
            order_remaining_quantity,
            ask.quantity
        );
        
        // Create new trade with executed quantity
        Trade const new_trade = {
            incoming.id,
            ask.id,
            ask.price_ticks,
            executed_quantity
        };

        // Append new_trade to the result variable's trades vector
        result.trades.push_back(new_trade);

        // Subtract new_trade quantity from both the incoming order
        // and the asks quantity
        order_remaining_quantity -= new_trade.quantity;
        ask.quantity -= new_trade.quantity;
        if (ask.quantity == 0)
        {
            asks_.erase(asks_.begin()); // remove the resting ask from the order book
        }
    }
    }

void OrderBook::matchSellOrder(
        const Order& incoming,
        Quantity& order_remaining_quantity,
        SubmissionResult& result)
    {
    while (!bids_.empty() && order_remaining_quantity > 0)
        {
            Order& bid = bids_.front();
            if (bid.price_ticks < incoming.price_ticks)
            {
                // Stop matching
                break;
            }

            // Calculate executed quantity
            Quantity executed_quantity = std::min(
                order_remaining_quantity,
                bid.quantity
            );
            
            // Create new trade with executed quantity
            Trade const new_trade = {
                bid.id,
                incoming.id,
                bid.price_ticks,
                executed_quantity
            };

            // Append new_trade to the result variable's trades vector
            result.trades.push_back(new_trade);

            // Subtract new_trade quantity from both the incoming order
            // and the bids quantity
            order_remaining_quantity -= new_trade.quantity;
            bid.quantity -= new_trade.quantity;
            if (bid.quantity == 0)
            {
                bids_.erase(bids_.begin()); // remove the resting bid from the order book
            }
        }
    }

bool OrderBook::addOrder(const Order& newOrder)
{
    if (!isValid(newOrder))
    {
        return false;
    }

    // Check if newOrder id is a duplicate
    if (containsOrderId(newOrder.id))
    {
        return false;
    }

    if (newOrder.side == Side::Buy)
    {  
        bids_.push_back(newOrder);

        // Sort the bids_ vector by highest price
        std::stable_sort(bids_.begin(), bids_.end(), [](const Order& a, const Order& b)
            {
                return a.price_ticks > b.price_ticks;
            });
    }
    else
    {   
        asks_.push_back(newOrder);

        // Sort the asks_ vector by lowest price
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

    // Since we already sorted the vector by highest price we simply retrive the first index
    return bids_.front().price_ticks;
}

std::optional<PriceTicks> OrderBook::bestAsk() const
{
    if (asks_.empty())
    {
        return std::nullopt;
    }

    // Since we already sorted the vector by lowest price we simply retrive the first index
    return asks_.front().price_ticks;
}

std::optional<OrderId> OrderBook::bestBidOrderId() const
{
    if (bids_.empty())
    {
        return std::nullopt;
    }

    // Since we already sorted the vector by highest price we simply retrive the first index
    return bids_.front().id;

}

std::optional<OrderId> OrderBook::bestAskOrderId() const
{
    if (asks_.empty())
    {
        return std::nullopt;
    }    

    // Since we already sorted the vector by lowest price we simply retrive the first index
    return asks_.front().id;

}

std::optional<Trade> OrderBook::tryExecuteFullMatch(const Order& incoming)
{
    // Reject invalid orders (such as negative price)
    if (!isValid(incoming))
    {
        return std::nullopt;
    }

    // Check order book for duplicate IDs
    if (containsOrderId(incoming.id))
    {
        return std::nullopt;
    }

    if (incoming.side == Side::Buy)
    {
        if (asks_.size() == 0) // No asks in the order book
        {
            return std::nullopt;
        }
        else
        {
        // examine highest-priority order only, which is the first index
        // since we sort both the asks and bids by price-time priority
        // need to check if price of incoming is greater than price of selected ask
        if (incoming.price_ticks >= asks_[0].price_ticks &&
            incoming.quantity == asks_[0].quantity)
        {
            // create a trade
            const Trade trade{incoming.id, asks_[0].id, asks_[0].price_ticks,
                asks_[0].quantity}; 

            // remove ask from asks order book
            asks_.erase(asks_.begin());
            assert(checkInvariants());
            return trade;
        }
        else
        {
            // reject the trade
            return std::nullopt;
        }
        }
    }
    else // Side::Sell
    {
        if (bids_.size() == 0) // No bids in the order book
        {
            return std::nullopt;
        }
        else
        {
            // same like above
            if (incoming.price_ticks <= bids_[0].price_ticks &&
                incoming.quantity == bids_[0].quantity)
            {
                // create a trade
                const Trade trade{bids_[0].id, incoming.id, bids_[0].price_ticks, incoming.quantity}; 

                // remove bid from bids order book
                bids_.erase(bids_.begin());
                assert(checkInvariants());
                return trade;
            }
            else
            {
                // reject the trade
                return std::nullopt;
            }
        }
    }
}

SubmissionResult OrderBook::submitOrder(const Order& incoming)
{
    // Validate the incoming order.
    if (!isValid(incoming))
    {
        return {SubmissionStatus::RejectedInvalid, {}, 0};
    }

    // Check for a duplicate order ID.
    if (containsOrderId(incoming.id))
    {
        return {SubmissionStatus::RejectedDuplicate, {}, 0};
    }

    // Create the result and track remaining quantity.
    SubmissionResult result{
        SubmissionStatus::Accepted,
        {},
        0
    };
    
    // Create a mutable copy of incoming order quantity
    Quantity order_remaining_quantity{incoming.quantity};

    // If incoming is BUY, match against asks.
    if (incoming.side == Side::Buy)
    {   
        matchBuyOrder(incoming, order_remaining_quantity, result);
    }

    // If incoming is SELL, match against bids.
    else if (incoming.side == Side::Sell)
    {   
        matchSellOrder(incoming, order_remaining_quantity, result);
    }

    // Update remaining quantity
    result.resting_quantity = order_remaining_quantity;

    // Add any unfilled quantity to the book.
    if (order_remaining_quantity > 0)
    {
        const Order remainder{
            incoming.id,
            incoming.side,
            incoming.price_ticks,
            order_remaining_quantity
        };

        if (!addOrder(remainder))
        {
            throw std::logic_error(
                "Unexpected failure inserting remaining order"
            );
        }
    }

    // Return the submission result.
    assert(checkInvariants());
    return result;

}

bool OrderBook::cancelOrder(OrderId id)
{
    // Search the bids
    auto it = std::find_if(
        bids_.begin(),
        bids_.end(),
        [id](const Order& order)
        {
            return order.id == id;
        }
    );

    // If found, remove the order and report success
    if (it != bids_.end())
    {
        bids_.erase(it);
        assert(checkInvariants());
        return true;
    }

    // Search the asks
    auto it2 = std::find_if(
        asks_.begin(),
        asks_.end(),
        [id](const Order& order)
        {
            return order.id == id;
        }
    );

    // If found, remove the order and report success
    if (it2 != asks_.end())
    {
        asks_.erase(it2);
        assert(checkInvariants());
        return true;
    }

    return false;
}



} // namespace exchange
