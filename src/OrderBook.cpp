#include "exchange/OrderBook.hpp"

namespace exchange
{

bool OrderBook::addOrder(const Order& newOrder)
{
    if (!isValid(newOrder))
    {
        return false;
    }
    if (newOrder.side == Side::Buy)
    {  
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
        bids_.push_back(newOrder);
    }
    else
    {   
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
        asks_.push_back(newOrder);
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

    PriceTicks highest = bids_.front().price_ticks;

    for (const Order& order : bids_)
    {
        if (order.price_ticks > highest)
        {
            highest = order.price_ticks;
        }
    }

    return highest;
}


std::optional<PriceTicks> OrderBook::bestAsk() const
{
    if (asks_.empty())
    {
        return std::nullopt;
    }

    PriceTicks lowest = asks_.front().price_ticks;

    for (const Order& order : asks_)
    {
        if (order.price_ticks < lowest)
        {
            lowest = order.price_ticks;
        }
    }

    return lowest;
}


} // namespace exchange
