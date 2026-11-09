#include "exchange/Order.hpp"
#include "exchange/OrderBook.hpp"
#include "exchange/Trade.hpp"

#include <iostream>
#include <optional>

namespace
{
using namespace exchange;

bool check(bool condition, const char* testName)
{
    if (!condition)
    {
        std::cerr << "[FAIL] " << testName << '\n';
        return false;
    }

    std::cout << "[PASS] " << testName << '\n';
    return true;
}

bool checkTrade(const std::optional<Trade>& result,
                OrderId expectedBuyId,
                OrderId expectedSellId,
                PriceTicks expectedPrice,
                Quantity expectedQuantity,
                const char* testName)
{
    if (!result.has_value())
    {
        std::cerr << "[FAIL] " << testName << ": no trade returned\n";
        return false;
    }

    if (result->buy_order_id != expectedBuyId ||
        result->sell_order_id != expectedSellId ||
        result->price_ticks != expectedPrice ||
        result->quantity != expectedQuantity)
    {
        std::cerr << "[FAIL] " << testName << '\n';
        std::cerr << "  Expected: buy=" << expectedBuyId
                  << ", sell=" << expectedSellId
                  << ", price=" << expectedPrice
                  << ", quantity=" << expectedQuantity << '\n';
        std::cerr << "  Actual:   buy=" << result->buy_order_id
                  << ", sell=" << result->sell_order_id
                  << ", price=" << result->price_ticks
                  << ", quantity=" << result->quantity << '\n';
        return false;
    }

    std::cout << "[PASS] " << testName << '\n';
    return true;
}
} // namespace

int main()
{
    using namespace exchange;

    // Test 1: An empty book cannot execute a trade.
    {
        OrderBook book;
        const Order incoming{9004, Side::Buy, 10200, 50};
        const auto result = book.tryExecuteFullMatch(incoming);

        if (!check(!result.has_value() &&
                   book.bidCount() == 0 && book.askCount() == 0,
                   "Empty order book returns no trade"))
            return 1;
    }

    // Test 2: Incoming buy matches resting ask at the ASK's price.
    {
        OrderBook book;
        const Order resting{1001, Side::Sell, 10000, 50};
        const Order incoming{9001, Side::Buy, 10200, 50};

        if (!check(book.addOrder(resting), "Set up incoming-buy test")) return 1;

        const auto result = book.tryExecuteFullMatch(incoming);
        if (!checkTrade(result, 9001, 1001, 10000, 50,
                        "Incoming buy: price, IDs and quantity")) return 1;
        if (!check(book.askCount() == 0 && book.bidCount() == 0,
                   "Incoming buy: resting ask removed, buy not inserted")) return 1;
    }

    // Test 3: Incoming sell matches resting bid at the BID's price.
    {
        OrderBook book;
        const Order resting{2001, Side::Buy, 10200, 50};
        const Order incoming{8001, Side::Sell, 10000, 50};

        if (!check(book.addOrder(resting), "Set up incoming-sell test")) return 1;

        const auto result = book.tryExecuteFullMatch(incoming);
        if (!checkTrade(result, 2001, 8001, 10200, 50,
                        "Incoming sell: price, IDs and quantity")) return 1;
        if (!check(book.bidCount() == 0 && book.askCount() == 0,
                   "Incoming sell: resting bid removed, sell not inserted")) return 1;
    }

    // Test 4: A buy below the best ask does not match or change the book.
    {
        OrderBook book;
        const Order resting{1002, Side::Sell, 10100, 50};
        const Order incoming{9002, Side::Buy, 10000, 50};

        if (!check(book.addOrder(resting), "Set up non-crossing buy test")) return 1;

        const auto result = book.tryExecuteFullMatch(incoming);
        if (!check(!result.has_value() &&
                   book.askCount() == 1 && book.bidCount() == 0 &&
                   book.bestAsk() == 10100 && book.bestAskOrderId() == 1002,
                   "Non-crossing buy: no trade; book unchanged")) return 1;
    }

    // Test 5: A sell above the best bid does not match or change the book.
    {
        OrderBook book;
        const Order resting{2002, Side::Buy, 10000, 50};
        const Order incoming{8002, Side::Sell, 10100, 50};

        if (!check(book.addOrder(resting), "Set up non-crossing sell test")) return 1;

        const auto result = book.tryExecuteFullMatch(incoming);
        if (!check(!result.has_value() &&
                   book.bidCount() == 1 && book.askCount() == 0 &&
                   book.bestBid() == 10000 && book.bestBidOrderId() == 2002,
                   "Non-crossing sell: no trade; book unchanged")) return 1;
    }

    // Test 6: Equal buy and sell prices can execute a trade.
    {
        OrderBook book;
        const Order resting{1003, Side::Sell, 10000, 50};
        const Order incoming{9003, Side::Buy, 10000, 50};

        if (!check(book.addOrder(resting), "Set up equal-price test")) return 1;

        const auto result = book.tryExecuteFullMatch(incoming);
        if (!checkTrade(result, 9003, 1003, 10000, 50,
                        "Equal prices match")) return 1;
        if (!check(book.askCount() == 0 && book.bidCount() == 0,
                   "Equal-price execution removes resting order")) return 1;
    }

    // Test 7: Unequal quantities do not match.
    {
        OrderBook book;
        const Order resting{1004, Side::Sell, 10000, 100};
        const Order incoming{9005, Side::Buy, 10200, 50};

        if (!check(book.addOrder(resting), "Set up quantity-mismatch test")) return 1;

        const auto result = book.tryExecuteFullMatch(incoming);
        if (!check(!result.has_value() &&
                   book.askCount() == 1 && book.bidCount() == 0 &&
                   book.bestAsk() == 10000 && book.bestAskOrderId() == 1004,
                   "Unequal quantities: no trade; book unchanged")) return 1;
    }

    // Test 8: An incoming order cannot reuse an existing ID on the other side.
    {
        OrderBook book;
        const Order resting{1005, Side::Sell, 10000, 50};
        const Order duplicateId{1005, Side::Buy, 10200, 50};

        if (!check(book.addOrder(resting), "Set up duplicate-ID test")) return 1;

        const auto result = book.tryExecuteFullMatch(duplicateId);
        if (!check(!result.has_value() &&
                   book.askCount() == 1 && book.bidCount() == 0 &&
                   book.bestAsk() == 10000 && book.bestAskOrderId() == 1005,
                   "Duplicate ID across sides: no trade; book unchanged")) return 1;
    }

    // Test 9: Invalid incoming order must be rejected even if its price crosses.
    {
        OrderBook book;
        const Order resting{2003, Side::Buy, 10200, 50};
        const Order invalid{8003, Side::Sell, -500, 50};

        if (!check(book.addOrder(resting), "Set up invalid-order test")) return 1;

        const auto result = book.tryExecuteFullMatch(invalid);
        if (!check(!result.has_value() &&
                   book.bidCount() == 1 && book.askCount() == 0 &&
                   book.bestBid() == 10200 && book.bestBidOrderId() == 2003,
                   "Invalid incoming order: no trade; book unchanged")) return 1;
    }

    // Test 10: Earlier resting ask wins when prices are equal (FIFO).
    {
        OrderBook book;
        const Order first{1101, Side::Sell, 10000, 50};
        const Order second{1102, Side::Sell, 10000, 50};
        const Order incoming{9101, Side::Buy, 10200, 50};

        if (!check(book.addOrder(first) && book.addOrder(second),
                   "Set up ask FIFO test")) return 1;

        const auto result = book.tryExecuteFullMatch(incoming);
        if (!checkTrade(result, 9101, 1101, 10000, 50,
                        "Ask FIFO: oldest order trades first")) return 1;
        if (!check(book.askCount() == 1 && book.bidCount() == 0 &&
                   book.bestAsk() == 10000 && book.bestAskOrderId() == 1102,
                   "Ask FIFO: later order remains in book")) return 1;
    }

    // Test 11: Earlier resting bid wins when prices are equal (FIFO).
    {
        OrderBook book;
        const Order first{2101, Side::Buy, 10200, 50};
        const Order second{2102, Side::Buy, 10200, 50};
        const Order incoming{8101, Side::Sell, 10000, 50};

        if (!check(book.addOrder(first) && book.addOrder(second),
                   "Set up bid FIFO test")) return 1;

        const auto result = book.tryExecuteFullMatch(incoming);
        if (!checkTrade(result, 2101, 8101, 10200, 50,
                        "Bid FIFO: oldest order trades first")) return 1;
        if (!check(book.bidCount() == 1 && book.askCount() == 0 &&
                   book.bestBid() == 10200 && book.bestBidOrderId() == 2102,
                   "Bid FIFO: later order remains in book")) return 1;
    }

    // Test 12: Better price takes priority over earlier arrival.
    {
        OrderBook book;
        const Order older{1201, Side::Sell, 10100, 50};
        const Order better{1202, Side::Sell, 10000, 50};
        const Order incoming{9201, Side::Buy, 10200, 50};

        if (!check(book.addOrder(older) && book.addOrder(better),
                   "Set up price-priority test")) return 1;

        const auto result = book.tryExecuteFullMatch(incoming);
        if (!checkTrade(result, 9201, 1202, 10000, 50,
                        "Price priority: better-priced ask trades first")) return 1;
        if (!check(book.askCount() == 1 && book.bidCount() == 0 &&
                   book.bestAsk() == 10100 && book.bestAskOrderId() == 1201,
                   "Price priority: older, worse-priced ask remains")) return 1;
    }

    std::cout << "\nAll matching tests PASSED\n";
    return 0;
}
