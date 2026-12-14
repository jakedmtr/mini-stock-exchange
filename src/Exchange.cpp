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

        // Construct an empty book only if the symbol is not already registered.
        return books_.try_emplace(symbol).second;

    }

    bool Exchange::hasStock(const std::string& symbol) const    
    {
        // Symbol lookup is case-sensitive.
        return books_.find(symbol) != books_.end();
    }

    std::size_t Exchange::stockCount() const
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

        // Associate each execution with its symbol before recording it.
        for (const auto& trade : result.trades)
        {
            TradeRecord record{symbol, trade};

            trade_history_.emplace_back(record);
        }

        return result;

    }

    CancelStatus Exchange::cancelOrder(const std::string& symbol, OrderId id)
    {
        auto it = books_.find(symbol);

        if (it == books_.end())
        {
            return CancelStatus::StockNotFound;
        }

        if (!it->second.cancelOrder(id))
        {
            return CancelStatus::OrderNotFound;
        }

        return CancelStatus::Cancelled;
    }

    const OrderBook* Exchange::findOrderBook(const std::string& symbol) const
    {
        auto it = books_.find(symbol);

        if (it != books_.end())
        {
            return &it->second;
        }

        return nullptr;
    }

    // For example: const auto& history = exchange.tradeHistory();
    /*
    Iterate with: 
    for (const auto& record : history)
        {
        cout << record.symbol << ": "
            << record.trade.quantity << " shares @ "
            << record.trade.price_ticks << '\n';
        }
    */
    const std::vector<TradeRecord>& Exchange::tradeHistory() const
    {
        return trade_history_;
    }

    // For example: auto history = exchange.tradeHistory("AAPL");
    std::vector<TradeRecord> 
    Exchange::tradeHistory(const std::string& symbol) const
    {
        std::vector<TradeRecord> filtered_history;

        for (const TradeRecord& trade : trade_history_)
        {
            if (trade.symbol == symbol)
            {
                filtered_history.push_back(trade);
            }
        }

        return filtered_history;
    }

    std::uint64_t Exchange::tradedVolume(const std::string& symbol) const
    {
        std::uint64_t volume = 0;

        for (const TradeRecord& record : trade_history_)
        {

            if (record.symbol == symbol)
            {
                volume += record.trade.quantity;
            }

        }

        return volume;
    }

} // namespace exchange
