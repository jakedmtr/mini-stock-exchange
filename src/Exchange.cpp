#include "exchange/Exchange.hpp"
#include "exchange/OrderBook.hpp"
#include <iostream>

using std::cout;

namespace exchange
{

    bool Exchange::addStock(const std::string& symbol)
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

    std::optional<SubmissionResult> Exchange::submitOrder(const std::string& symbol, const Order& order)
    {   
        auto it = books_.find(symbol);

        if (it == books_.end())
        {
            return std::nullopt;
        }

        return it->second.submitOrder(order);
    }
 
} // namespace exchange