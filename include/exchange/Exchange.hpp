#pragma once

#include "exchange/Order.hpp"
#include "exchange/OrderBook.hpp"
#include "exchange/TradeRecord.hpp"
#include <unordered_map>
#include <string>
#include <cstddef>

namespace exchange
{

enum class CancelStatus
{
    Cancelled,
    StockNotFound,
    OrderNotFound
};

// Manages the order books for registered stock symbols and records trades.
class Exchange
{
    public:
        // Registers a stock symbol with an empty order book. Returns false if
        // `symbol` is empty or already registered.
        [[nodiscard]] bool addStock(const std::string& symbol);

        [[nodiscard]] bool hasStock(const std::string& symbol) const;

        [[nodiscard]] std::size_t stockCount() const;

        // Submits an order to the book for `symbol` and records resulting trades.
        // A disengaged optional indicates that the symbol is not registered.
        [[nodiscard]] std::optional<SubmissionResult> 
        submitOrder(const std::string& symbol, const Order& order);

        // Cancels the order identified by `id` in the book for `symbol`.
        // Returns StockNotFound if the symbol is unregistered.
        // Returns OrderNotFound if the order is not resting.
        // Returns Cancelled on successful cancellation.
        [[nodiscard]] CancelStatus cancelOrder(const std::string& symbol, OrderId id);

        // Returns a non-owning pointer to the book for `symbol`, or nullptr
        // if the symbol is not registered. The exchange owns the book.
        [[nodiscard]] const OrderBook* 
        findOrderBook(const std::string& symbol) const;

        // Returns a reference to the exchange-wide trade history.
        // The reference must not outlive the exchange.
        [[nodiscard]] const std::vector<TradeRecord>& tradeHistory() const;

        // Returns a copy of the trade history filtered by `symbol`.
        [[nodiscard]] std::vector<TradeRecord>
        tradeHistory(const std::string& symbol) const;

        // Calculate the total trading volume filtered by `symbol`
        // Trading volume is the total quantity of shares that have been 
        // traded over a given period
        // the time period is the lifetime of the Exchange object
        [[nodiscard]] std::uint64_t tradedVolume(const std::string& symbol) const;


    private:
        std::unordered_map<std::string, OrderBook> books_;

        std::vector<TradeRecord> trade_history_;
};

} // namespace exchange
