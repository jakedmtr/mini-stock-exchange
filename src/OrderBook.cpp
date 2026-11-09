#include "exchange/OrderBook.hpp"
#include "exchange/Trade.hpp"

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

} // namespace exchange
