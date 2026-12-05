#pragma once

#include "exchange/Order.hpp"
#include "exchange/OrderBook.hpp"
#include "exchange/TradeRecord.hpp"
#include <unordered_map>
#include <string>
#include <cstddef>

namespace exchange
{

class Exchange
{
    public:
        [[nodiscard]] bool addStock(const std::string& symbol);

        [[nodiscard]] bool hasStock(const std::string& symbol) const;

        [[nodiscard]] std::size_t stockCount() const;

        [[nodiscard]] std::optional<SubmissionResult> 
        submitOrder(const std::string& symbol, const Order& order);

        [[nodiscard]] bool cancelOrder(const std::string& symbol, OrderId id);

        [[nodiscard]] const OrderBook* 
        findOrderBook(const std::string& symbol) const;

    private:
        std::unordered_map<std::string, OrderBook> books_;

        std::vector<TradeRecord> trade_history_;
};

} // namespace exchange
