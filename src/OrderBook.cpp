#include "exchange/OrderBook.hpp"
#include "exchange/Trade.hpp"
#include <stdexcept>
#include <algorithm>
#include <iostream>

using std::cout;

namespace exchange
{

bool OrderBook::addOrder(const Order& newOrder)
{
    if (!isValid(newOrder))
    {
        return false;
    }

    for (const Order& order : bids_) // Check bids
    {
        if (order.id == newOrder.id)
        {
            return false; // Duplicate order ID
        }
    }
    for (const Order& order : asks_) // Check asks
    {
        if (order.id == newOrder.id)
        {
            return false; // Duplicate order ID
        }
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

    // Check bids for duplicate IDs
    for (const Order& order : bids_)
    {
        if (order.id == incoming.id)
        {
            return std::nullopt; // Duplicate order ID
        }
    }
    // Check asks for duplicate IDs
    for (const Order& order : asks_)
    {
        if (order.id == incoming.id)
        {
            return std::nullopt;
        }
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
    for (const Order& order : bids_) // Check bids
    {
        if (order.id == incoming.id)
        {
        return {SubmissionStatus::RejectedDuplicate, {}, 0};
        }
    }
    for (const Order& order : asks_) // Check asks
    {
        if (order.id == incoming.id)
        {
        return {SubmissionStatus::RejectedDuplicate, {}, 0};
        }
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

    // If incoming is SELL, match against bids.
    else if (incoming.side == Side::Sell)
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
    return result;

}

bool OrderBook::cancelOrder(OrderId id)
{
    OrderId target_id = id;

    bool passed = true;

    // Search the bids
    auto it = std::find_if(
        bids_.begin(),
        bids_.end(),
        [target_id](const Order& order)
        {
            return order.id == target_id;
        }
    );

    // If found, remove the order and report success
    if (it != bids_.end())
    {
        cout << "Order: " << it->id << " cancelled\n";
        bids_.erase(it);
        return true;
    }
    else
    {
        cout << "Order not found\n";
        passed = false;
    }

    // Search the asks
    auto it2 = std::find_if(
        asks_.begin(),
        asks_.end(),
        [target_id](const Order& order)
        {
            return order.id == target_id;
        }
    );

    // If found, remove the order and report success
    if (it2 != asks_.end())
    {
        cout << "Order: " << it2->id << " cancelled\n";
        asks_.erase(it2);
        return true;
    }
    else
    {
        cout << "Order not found\n";
        passed = false;
    }

    // Report failure if neither side contains the ID
    if (!passed)
    {
        cout << "Error: Order not found\n";
        return passed;
    }
}

} // namespace exchange
