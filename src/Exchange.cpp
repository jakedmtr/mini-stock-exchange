#include "exchange/Exchange.hpp"
#include "exchange/OrderBook.hpp"
#include <iostream>

using std::cout;

namespace exchange
{

    bool Exchange::addStock(const std::string& symbol)
        // Add a new stock to the exchange
    {
        if (symbol.empty())
        {
            return false;
        }

        return books_.try_emplace(symbol).second;

    }

    bool Exchange::hasStock(const std::string& symbol) const    
        // Checks if the order book associated with symbol currently 
        // exist inside the exchange
        // is case-sensitive
    {
        return books_.find(symbol) != books_.end();
    }

    std::size_t Exchange::stockCount() const
        // Returns the total number of financial instruments currently
        // registered with the exchange
    {
        return books_.size();
    }

    std::optional<SubmissionResult> 
    Exchange::submitOrder(const std::string& symbol, const Order& order)
    {   
        auto it = books_.find(symbol);

        if (it == books_.end())
        {
            return std::nullopt;
        }

        auto result = it->second.submitOrder(order);

        // Create a record of each trade
        for (const auto& trade : result.trades)
        {
            TradeRecord record{symbol, trade};

            trade_history_.emplace_back(record);
        }

        return result;

    }

    bool Exchange::cancelOrder(const std::string& symbol, OrderId id)
    {   
        auto it = books_.find(symbol);

        if (it == books_.end())
        {
            return false;
        }
        
        return it->second.cancelOrder(id);

    }

    const OrderBook* Exchange::findOrderBook(const std::string& symbol) const
        // Access relevant OrderBook object
    {
        auto it = books_.find(symbol);

        if (it != books_.end())
        {
            return &it->second;
        }

        return nullptr;
    }
 
} // namespace exchange