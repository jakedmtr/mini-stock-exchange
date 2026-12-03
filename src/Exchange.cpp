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

    // Ignore for now; just a placeholder
    bool Exchange::hasStock(const std::string& symbol) const
    {
        return true;
    }

    // Ignore for now; just a placeholder
    std::size_t Exchange::stockCount() const
    {
        return 1;
    }

} // namespace exchange