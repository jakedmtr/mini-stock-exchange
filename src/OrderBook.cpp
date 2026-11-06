#include "exchange/OrderBook.hpp"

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

} // namespace exchange
