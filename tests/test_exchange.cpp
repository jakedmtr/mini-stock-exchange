#include "exchange/OrderBook.hpp"
#include "exchange/Exchange.hpp"
#include "exchange/TradeRecord.hpp"
#include <iostream>

namespace
{
using namespace exchange;
using std::cerr;
using std::cout;

constexpr int number_of_tests = 9;

// Test 1: Add stocks by symbol name
bool testAddStock()
    // Expected: AAPL returns true, addStock MSFT returns true
    // addStock AAPL again returns false, addStock emptystring returns false
{
    constexpr int test_number = 1;
    
    Exchange exchange;

    if (!exchange.addStock("AAPL")) // expect return true
    {
        cerr << "TEST "<< test_number << " FAIL: Expected addStock(AAPL) (1) to return true\n";
        return false;
    }

    if (!exchange.addStock("MSFT")) // expect return true
    {
        cerr << "TEST "<< test_number << " FAIL: Expected addStock(MSFT) to return true\n";
        return false;
    }

    if (exchange.addStock("AAPL")) // expect return false
    {
        cerr << "TEST "<< test_number << " FAIL: Expected addStock(AAPL) (2) to return false\n";
        return false;
    }

    if (exchange.addStock("")) // expect return false
    {
        cerr << "TEST "<< test_number << " FAIL: Expected addStock(emptystring) to return false\n";
        return false;
    }

    cout << "PASS ["<<test_number << "/" << number_of_tests << "]: testAddStock\n";
    return true;
}

// Test 2: Check if a orderbook exists for a particular stock
bool testHasStock()
    // Expected: AAPL first returns false, then returns true after doing addStock
    // MSFT returns false, aapl returns false, emptystring returns false
{
    constexpr int test_number = 2;
    
    Exchange exchange;

    if (exchange.hasStock("AAPL")) // expect false
    {
        cerr << "TEST "<< test_number << " FAIL: Expected hasStock(AAPL) (1) to return false\n";
        return false;
    }

    if (!exchange.addStock("AAPL")) // expect true
    {
        cerr << "TEST "<< test_number << " FAIL: Expected addStock(AAPL) to return true\n";
        return false;
    }

    if (!exchange.hasStock("AAPL")) // expect true
    {
        cerr << "TEST "<< test_number << " FAIL: Expected hasStock(AAPL) (2) to return true\n";
        return false;
    }

    if (exchange.hasStock("MSFT")) // expect false
    {
        cerr << "TEST "<< test_number << " FAIL: Expected hasStock(MSFT) to return false\n";
        return false;
    }

    if (exchange.hasStock("aapl")) // expect false
    {
        cerr << "TEST "<< test_number << " FAIL: Expected hasStock(aapl) to return false\n";
        return false;
    }

    if (exchange.hasStock("")) // expect false
    {
        cerr << "TEST "<< test_number << " FAIL: Expected hasStock(emptystring) to return false\n";
        return false;
    }   

    cout << "PASS ["<<test_number << "/" << number_of_tests << "]: testAddStock\n";
    return true;
}

// Test 3: Check the numbers of stocks in the exchange
bool testStockCount()
    // Expected: AAPL first returns false, then returns true after doing addStock
    // MSFT returns false, aapl returns false, emptystring returns false
{
    constexpr int test_number = 3;
    
    Exchange exchange;

    if (exchange.stockCount() != 0) // expect 0
    {
        cerr << "TEST "<< test_number << " FAIL: Expected stock count to return 0\n";
        return false;
    }

    if (!exchange.addStock("AAPL")) // expect return true
    {
        cerr << "TEST "<< test_number << " FAIL: Expected addStock(AAPL) (1) to return true\n";
        return false;
    }

    if (exchange.stockCount() != 1) // expect 1
    {
        cerr << "TEST "<< test_number << " FAIL: Expected stock count to return 1\n";
        return false;
    }

    if (!exchange.addStock("MSFT")) // expect return true
    {
        cerr << "TEST "<< test_number << " FAIL: Expected addStock(MSFT) to return true\n";
        return false;
    }
    if (exchange.stockCount() != 2) // expect 2
    {
        cerr << "TEST "<< test_number << " FAIL: Expected stock count to return 2\n";
        return false;
    }

    if (exchange.addStock("AAPL")) // expect return false
    {
        cerr << "TEST "<< test_number << " FAIL: Expected addStock(AAPL) (2) to return false\n";
        return false;
    }

    if (exchange.stockCount() != 2) // expect 2 still
    {
        cerr << "TEST "<< test_number << " FAIL: Expected stock count to return 2\n";
        return false;
    }

    if (exchange.addStock("")) // expect return false
    {
        cerr << "TEST "<< test_number << " FAIL: Expected addStock(emptystring) to return true\n";
        return false;
    }

    if (exchange.stockCount() != 2) // expect 2 still
    {
        cerr << "TEST "<< test_number << " FAIL: Expected stock count to return 2\n";
        return false;
    }

    if (!exchange.addStock("NVDA")) // expect return true
    {
        cerr << "TEST "<< test_number << " FAIL: Expected addStock(NVDA) to return true\n";
        return false;
    }

    if (exchange.stockCount() != 3) // expect 3
    {
        cerr << "TEST "<< test_number << " FAIL: Expected stock count to return 3\n";
        return false;
    }

    cout << "PASS ["<<test_number << "/" << number_of_tests << "]: testStockCount\n";
    return true;
}

// Test 4: Submit orders to different stocks in the exchange
bool testSubmitOrder()
    // Expected:
    //  Valid orders for registered stocks are accepted
    //  Orders for unregistered stocks return std::nullopt
    //  Unregistered stocks are not automatically created
    //  Invalid orders are rejected
    //  Orders belonging to different stocks do not match
    //  Compatible orders belonging to the same stock match
{
    constexpr int test_number = 4;

    Exchange exchange;

    // Register two stocks
    if (!exchange.addStock("AAPL") ||
        !exchange.addStock("MSFT"))
    {
        cerr << "TEST " << test_number << " FAIL: Stock registration failed\n";
        return false;
    }

    // Define orders
    const Order buy1{1001, Side::Buy, 100, 50};
    const Order sell1{1002, Side::Sell, 100, 50};
    const Order sell2{1003, Side::Sell, 100, 50};
    const Order buy2{1004, Side::Buy, 100, 50};
    const Order invalid{1005, Side::Buy, 100, 0};

    // Submit a valid buy order to AAPL
    const auto result1 = exchange.submitOrder("AAPL", buy1);

    if (!result1.has_value())
    {
        cerr << "TEST " << test_number << " FAIL: Expected a SubmissionResult for AAPL\n";
        return false;
    }

    if (result1->status != SubmissionStatus::Accepted)
    {
        cerr << "TEST " << test_number << " FAIL: Expected AAPL buy order to be accepted\n";
        return false;
    }

    if (!result1->trades.empty())
    {
        cerr << "TEST " << test_number << " FAIL: Expected zero trades for first AAPL order\n";
        return false;
    }

    if (result1->resting_quantity != 50)
    {
        cerr << "TEST " << test_number << " FAIL: Expected AAPL resting quantity to be 50\n";
        return false;
    }

    // Submit an order to an unregistered stock
    const auto result2 = exchange.submitOrder("TSLA", buy1);

    if (result2.has_value())
    {
        cerr << "TEST " << test_number << " FAIL: Expected TSLA submission to return nullopt\n";
        return false;
    }

    // Ensure TSLA was not automatically registered
    if (exchange.hasStock("TSLA"))
    {
        cerr << "TEST " << test_number << " FAIL: TSLA was incorrectly registered\n";
        return false;
    }

    if (exchange.stockCount() != 2)
    {
        cerr << "TEST " << test_number << " FAIL: Expected stock count to remain 2\n";
        return false;
    }

    // Submit an invalid order to a registered stock
    const auto result3 = exchange.submitOrder("AAPL", invalid);

    if (!result3.has_value())
    {
        cerr << "TEST " << test_number << " FAIL: Expected a SubmissionResult for invalid order\n";
        return false;
    }

    if (result3->status == SubmissionStatus::Accepted)
    {
        cerr << "TEST " << test_number << " FAIL: Invalid order was incorrectly accepted\n";
        return false;
    }

    if (!result3->trades.empty())
    {
        cerr << "TEST " << test_number << " FAIL: Invalid order generated trades\n";
        return false;
    }

    // Submit a compatible sell order to a different stock
    const auto result4 = exchange.submitOrder("MSFT", sell1);

    if (!result4.has_value())
    {
        cerr << "TEST " << test_number << " FAIL: Expected a SubmissionResult for MSFT\n";
        return false;
    }

    if (result4->status != SubmissionStatus::Accepted)
    {
        cerr << "TEST " << test_number << " FAIL: Expected MSFT sell order to be accepted\n";
        return false;
    }

    if (!result4->trades.empty())
    {
        cerr << "TEST " << test_number << " FAIL: Orders belonging to different stocks matched\n";
        return false;
    }

    if (result4->resting_quantity != 50)
    {
        cerr << "TEST " << test_number << " FAIL: Expected MSFT resting quantity to be 50\n";
        return false;
    }

    // Submit a compatible sell order to AAPL
    const auto result5 = exchange.submitOrder("AAPL", sell2);

    if (!result5.has_value())
    {
        cerr << "TEST " << test_number << " FAIL: Expected a SubmissionResult for AAPL sell order\n";
        return false;
    }

    if (result5->status != SubmissionStatus::Accepted)
    {
        cerr << "TEST " << test_number << " FAIL: Expected AAPL sell order to be accepted\n";
        return false;
    }

    if (result5->trades.size() != 1)
    {
        cerr << "TEST " << test_number << " FAIL: Expected exactly one AAPL trade\n";
        return false;
    }

    // Verify the AAPL trade details
    const auto& trade1 = result5->trades[0];

    if (
        trade1.buy_order_id != 1001 ||
        trade1.sell_order_id != 1003 ||
        trade1.price_ticks != 100 ||
        trade1.quantity != 50)
    {
        cerr << "TEST " << test_number << " FAIL: Incorrect AAPL trade details\n";
        return false;
    }

    if (result5->resting_quantity != 0)
    {
        cerr << "TEST " << test_number << " FAIL: Expected zero remaining AAPL quantity\n";
        return false;
    }

    // Submit a compatible buy order to MSFT
    const auto result6 = exchange.submitOrder("MSFT", buy2);

    if (!result6.has_value())
    {
        cerr << "TEST " << test_number << " FAIL: Expected a SubmissionResult for MSFT buy order\n";
        return false;
    }

    if (result6->status != SubmissionStatus::Accepted)
    {
        cerr << "TEST " << test_number << " FAIL: Expected MSFT buy order to be accepted\n";
        return false;
    }

    if (result6->trades.size() != 1)
    {
        cerr << "TEST " << test_number << " FAIL: Expected exactly one MSFT trade\n";
        return false;
    }

    // Verify the MSFT trade details
    const auto& trade2 = result6->trades[0];

    if (
        trade2.buy_order_id != 1004 ||
        trade2.sell_order_id != 1002 ||
        trade2.price_ticks != 100 ||
        trade2.quantity != 50)
    {
        cerr << "TEST " << test_number << " FAIL: Incorrect MSFT trade details\n";
        return false;
    }

    if (result6->resting_quantity != 0)
    {
        cerr << "TEST " << test_number << " FAIL: Expected zero remaining MSFT quantity\n";
        return false;
    }

    cout << "PASS [" << test_number << "/" << number_of_tests << "]: testSubmitOrder\n";
    return true;
}

// Test 5: Cancel orders belonging to specific stocks
bool testCancelOrder()
    // Expected:
    //  Existing orders can be cancelled
    //  Nonexistent order IDs return false
    //  Unregistered stock symbols return false
    //  Already cancelled orders cannot be cancelled again
    //  Cancellation does not affect other order books
{
    constexpr int test_number = 5;

    Exchange exchange;

    // Register two stocks
    if (!exchange.addStock("AAPL") ||
        !exchange.addStock("MSFT"))
    {
        cerr << "TEST " << test_number << " FAIL: Stock registration failed\n";
        return false;
    }

    // Define orders with identical IDs for different stocks
    const Order order1{1001, Side::Buy, 100, 50};
    const Order order2{1001, Side::Buy, 200, 30};
    const Order order3{1002, Side::Sell, 110, 20};

    // Submit orders
    const auto result1 = exchange.submitOrder("AAPL", order1);
    const auto result2 = exchange.submitOrder("MSFT", order2);
    const auto result3 = exchange.submitOrder("AAPL", order3);

    if (
        !result1.has_value() ||
        !result2.has_value() ||
        !result3.has_value())
    {
        cerr << "TEST " << test_number << " FAIL: Missing submission result\n";
        return false;
    }

    if (
        result1->status != SubmissionStatus::Accepted ||
        result2->status != SubmissionStatus::Accepted ||
        result3->status != SubmissionStatus::Accepted)
    {
        cerr << "TEST " << test_number << " FAIL: Order submission failed\n";
        return false;
    }

    // Cancel an existing AAPL order
    if (exchange.cancelOrder("AAPL", 1001) != CancelStatus::Cancelled)
    {
        cerr << "TEST " << test_number << " FAIL: Expected successful AAPL order cancellation\n";
        return false;
    }

    // Retrieve both order books
    const OrderBook* aapl = exchange.findOrderBook("AAPL");
    const OrderBook* msft = exchange.findOrderBook("MSFT");

    if (aapl == nullptr || msft == nullptr)
    {
        cerr << "TEST " << test_number << " FAIL: Could not retrieve order books\n";
        return false;
    }

    // Verify AAPL order was removed
    if (aapl->bidCount() != 0)
    {
        cerr << "TEST " << test_number << " FAIL: Expected zero resting AAPL bids\n";
        return false;
    }

    // Verify the other AAPL order remains
    if (aapl->askCount() != 1)
    {
        cerr << "TEST " << test_number << " FAIL: Expected one resting AAPL ask\n";
        return false;
    }

    if (aapl->bestAsk() != 110 ||
        aapl->bestAskOrderId() != 1002)
    {
        cerr << "TEST " << test_number << " FAIL: Remaining AAPL ask was altered\n";
        return false;
    }

    // Verify MSFT order with identical ID remains unaffected
    if (msft->bidCount() != 1)
    {
        cerr << "TEST " << test_number << " FAIL: MSFT order was incorrectly removed\n";
        return false;
    }

    if (msft->bestBid() != 200 ||
        msft->bestBidOrderId() != 1001)
    {
        cerr << "TEST " << test_number << " FAIL: MSFT order was altered\n";
        return false;
    }

    // Attempt to cancel the same AAPL order again
    if (exchange.cancelOrder("AAPL", 1001) == CancelStatus::Cancelled)
    {
        cerr << "TEST " << test_number << " FAIL: Already cancelled order returned true\n";
        return false;
    }

    // Attempt to cancel a nonexistent order
    if (exchange.cancelOrder("AAPL", 9999) == CancelStatus::Cancelled)
    {
        cerr << "TEST " << test_number << " FAIL: Nonexistent order cancellation returned true\n";
        return false;
    }

    // Attempt to cancel an order for an unregistered stock
    if (exchange.cancelOrder("TSLA", 1001) == CancelStatus::Cancelled)
    {
        cerr << "TEST " << test_number << " FAIL: Unregistered stock cancellation returned true\n";
        return false;
    }

    // Verify unsuccessful cancellation did not register TSLA
    if (exchange.hasStock("TSLA") || exchange.stockCount() != 2)
    {
        cerr << "TEST " << test_number << " FAIL: Unregistered stock was incorrectly created\n";
        return false;
    }

    // Cancel the remaining AAPL sell order
    if (exchange.cancelOrder("AAPL", 1002) != CancelStatus::Cancelled)
    {
        cerr << "TEST " << test_number << " FAIL: AAPL sell order cancellation failed\n";
        return false;
    }

    // Cancel the MSFT buy order
    if (exchange.cancelOrder("MSFT", 1001) != CancelStatus::Cancelled)
    {
        cerr << "TEST " << test_number << " FAIL: MSFT order cancellation failed\n";
        return false;
    }

    // Both order books should now be empty
    if (
        aapl->bidCount() != 0 ||
        aapl->askCount() != 0 ||
        msft->bidCount() != 0 ||
        msft->askCount() != 0)
    {
        cerr << "TEST " << test_number << " FAIL: Expected both order books to be empty\n";
        return false;
    }

    cout << "PASS [" << test_number << "/" << number_of_tests << "]: testCancelOrder\n";
    return true;
}

// Test 6: Retrieve individual order books from the exchange
bool testFindOrderBook()
    // Expected:
    //  Unregistered stocks return nullptr
    //  Registered stocks return valid pointers
    //  Different stocks have distinct order books
    //  Retrieved order books contain the correct orders
    //  Repeated lookups return the same object
    //  Unsuccessful lookups do not register stocks
{
    constexpr int test_number = 6;

    Exchange exchange;

    // Attempt to retrieve an unregistered stock
    if (exchange.findOrderBook("AAPL") != nullptr)
    {
        cerr << "TEST " << test_number << " FAIL: Expected nullptr for unregistered AAPL\n";
        return false;
    }

    // Verify unsuccessful lookup did not register AAPL
    if (exchange.stockCount() != 0)
    {
        cerr << "TEST " << test_number << " FAIL: Expected stock count to remain 0\n";
        return false;
    }

    // Register two stocks
    if (!exchange.addStock("AAPL") ||
        !exchange.addStock("MSFT"))
    {
        cerr << "TEST " << test_number << " FAIL: Stock registration failed\n";
        return false;
    }

    // Retrieve both order books
    const OrderBook* aapl = exchange.findOrderBook("AAPL");
    const OrderBook* msft = exchange.findOrderBook("MSFT");

    if (aapl == nullptr)
    {
        cerr << "TEST " << test_number << " FAIL: Expected valid pointer for AAPL\n";
        return false;
    }

    if (msft == nullptr)
    {
        cerr << "TEST " << test_number << " FAIL: Expected valid pointer for MSFT\n";
        return false;
    }

    // Verify pointers refer to different objects
    if (aapl == msft)
    {
        cerr << "TEST " << test_number << " FAIL: AAPL and MSFT point to the same order book\n";
        return false;
    }

    // Both order books should initially be empty
    if (
        aapl->bidCount() != 0 ||
        aapl->askCount() != 0 ||
        msft->bidCount() != 0 ||
        msft->askCount() != 0)
    {
        cerr << "TEST " << test_number << " FAIL: Expected empty order books\n";
        return false;
    }

    // Define orders for different stocks
    const Order order1{1001, Side::Buy, 100, 50};
    const Order order2{1002, Side::Sell, 200, 30};

    // Submit orders
    const auto result1 = exchange.submitOrder("AAPL", order1);
    const auto result2 = exchange.submitOrder("MSFT", order2);

    if (
        !result1.has_value() ||
        !result2.has_value())
    {
        cerr << "TEST " << test_number << " FAIL: Missing submission result\n";
        return false;
    }

    if (
        result1->status != SubmissionStatus::Accepted ||
        result2->status != SubmissionStatus::Accepted)
    {
        cerr << "TEST " << test_number << " FAIL: Order submission failed\n";
        return false;
    }

    // Verify AAPL order book contents
    if (aapl->bidCount() != 1 || aapl->askCount() != 0)
    {
        cerr << "TEST " << test_number << " FAIL: Incorrect AAPL order counts\n";
        return false;
    }

    if (aapl->bestBid() != 100 ||
        aapl->bestBidOrderId() != 1001)
    {
        cerr << "TEST " << test_number << " FAIL: Incorrect AAPL bid details\n";
        return false;
    }

    // Verify MSFT order book contents
    if (msft->bidCount() != 0 || msft->askCount() != 1)
    {
        cerr << "TEST " << test_number << " FAIL: Incorrect MSFT order counts\n";
        return false;
    }

    if (msft->bestAsk() != 200 ||
        msft->bestAskOrderId() != 1002)
    {
        cerr << "TEST " << test_number << " FAIL: Incorrect MSFT ask details\n";
        return false;
    }

    // Verify repeated lookups return the same objects
    if (exchange.findOrderBook("AAPL") != aapl)
    {
        cerr << "TEST " << test_number << " FAIL: AAPL pointer has changed\n";
        return false;
    }

    if (exchange.findOrderBook("MSFT") != msft)
    {
        cerr << "TEST " << test_number << " FAIL: MSFT pointer has changed\n";
        return false;
    }

    // Attempt to retrieve an unregistered stock
    if (exchange.findOrderBook("TSLA") != nullptr)
    {
        cerr << "TEST " << test_number << " FAIL: Expected nullptr for TSLA\n";
        return false;
    }

    // Verify ticker symbols are case-sensitive
    if (exchange.findOrderBook("aapl") != nullptr)
    {
        cerr << "TEST " << test_number << " FAIL: Expected nullptr for lowercase aapl\n";
        return false;
    }

    // Attempt to retrieve an empty symbol
    if (exchange.findOrderBook("") != nullptr)
    {
        cerr << "TEST " << test_number << " FAIL: Expected nullptr for empty symbol\n";
        return false;
    }

    // Verify unsuccessful lookups did not create new stocks
    if (exchange.stockCount() != 2)
    {
        cerr << "TEST " << test_number << " FAIL: Expected stock count to remain 2\n";
        return false;
    }

    cout << "PASS [" << test_number << "/" << number_of_tests << "]: testFindOrderBook\n";
    return true;
}

// Helper function for tests 7 and 8
bool sameTradeHistory(const std::vector<TradeRecord>& actual,
                      const std::vector<TradeRecord>& expected)
{
    return std::ranges::equal(actual, expected,
        [](const TradeRecord& lhs, const TradeRecord& rhs)
        {
            return lhs.symbol == rhs.symbol &&
                   lhs.trade.buy_order_id == rhs.trade.buy_order_id &&
                   lhs.trade.sell_order_id == rhs.trade.sell_order_id &&
                   lhs.trade.price_ticks == rhs.trade.price_ticks &&
                   lhs.trade.quantity == rhs.trade.quantity;
        });
}

// Test 7: Full trade history
bool testTradeHistory()
{
    constexpr int test_number = 7;
    Exchange exchange;

    if (!exchange.tradeHistory().empty())
    {
        cerr << "TEST " << test_number << " FAIL: New exchange has trade records\n";
        return false;
    }

    if (!exchange.addStock("AAPL") || !exchange.addStock("MSFT"))
    {
        cerr << "TEST " << test_number << " FAIL: Stock registration failed\n";
        return false;
    }

    const auto aapl_ask = exchange.submitOrder("AAPL", {701, Side::Sell, 105, 4});
    if (!aapl_ask || aapl_ask->status != SubmissionStatus::Accepted ||
        !aapl_ask->trades.empty() || !exchange.tradeHistory().empty())
    {
        cerr << "TEST " << test_number << " FAIL: Expected an unmatched AAPL order and empty history\n";
        return false;
    }

    const auto invalid = exchange.submitOrder("AAPL", {706, Side::Buy, 110, 0});
    if (!invalid || invalid->status != SubmissionStatus::RejectedInvalid ||
        !exchange.tradeHistory().empty())
    {
        cerr << "TEST " << test_number << " FAIL: Expected invalid order rejection and empty history\n";
        return false;
    }

    const auto duplicate = exchange.submitOrder("AAPL", {701, Side::Buy, 110, 1});
    if (!duplicate || duplicate->status != SubmissionStatus::RejectedDuplicate ||
        !exchange.tradeHistory().empty())
    {
        cerr << "TEST " << test_number << " FAIL: Expected duplicate order rejection and empty history\n";
        return false;
    }

    if (exchange.submitOrder("TSLA", {707, Side::Buy, 110, 1}) ||
        !exchange.tradeHistory().empty())
    {
        cerr << "TEST " << test_number << " FAIL: Expected unknown stock submission to leave history empty\n";
        return false;
    }

    const auto better_aapl_ask = exchange.submitOrder("AAPL", {702, Side::Sell, 100, 3});
    const auto msft_ask = exchange.submitOrder("MSFT", {703, Side::Sell, 200, 2});
    if (!better_aapl_ask || better_aapl_ask->status != SubmissionStatus::Accepted ||
        !msft_ask || msft_ask->status != SubmissionStatus::Accepted ||
        !exchange.tradeHistory().empty())
    {
        cerr << "TEST " << test_number << " FAIL: Expected both asks to rest with an empty history\n";
        return false;
    }

    const std::vector<TradeRecord> expected{
        {"MSFT", {704, 703, 200, 2}},
        {"AAPL", {705, 702, 100, 3}},
        {"AAPL", {705, 701, 105, 4}},
    };

    const auto msft_buy = exchange.submitOrder("MSFT", {704, Side::Buy, 205, 2});
    if (!msft_buy || msft_buy->status != SubmissionStatus::Accepted ||
        msft_buy->trades.size() != 1 ||
        !sameTradeHistory(exchange.tradeHistory(), {expected.front()}))
    {
        cerr << "TEST " << test_number << " FAIL: Incorrect first trade record\n";
        return false;
    }

    const auto aapl_buy = exchange.submitOrder("AAPL", {705, Side::Buy, 110, 9});
    if (!aapl_buy || aapl_buy->status != SubmissionStatus::Accepted ||
        aapl_buy->trades.size() != 2 || aapl_buy->resting_quantity != 2 ||
        !sameTradeHistory(exchange.tradeHistory(), expected))
    {
        cerr << "TEST " << test_number << " FAIL: Incorrect trade history after the two-fill order\n";
        return false;
    }

    if (exchange.cancelOrder("AAPL", 705) != CancelStatus::Cancelled ||
        !sameTradeHistory(exchange.tradeHistory(), expected))
    {
        cerr << "TEST " << test_number << " FAIL: Expected successful cancellation and identical trade history\n";
        return false;
    }

    cout << "PASS [" << test_number << "/" << number_of_tests << "]: testFullTradeHistory\n";
    return true;
}

// Test 8: Filtered trade history
bool testFilteredTradeHistory()
{
    constexpr int test_number = 8;
    Exchange exchange;

    if (!exchange.addStock("AAPL") || !exchange.addStock("MSFT") ||
        !exchange.addStock("NVDA"))
    {
        cerr << "TEST " << test_number << " FAIL: Stock registration failed\n";
        return false;
    }

    const std::vector<TradeRecord> expected{
        {"AAPL", {802, 801, 105, 2}},
        {"MSFT", {804, 803, 200, 4}},
        {"AAPL", {806, 805, 100, 3}},
    };

    for (const auto& record : expected)
    {
        const auto& trade = record.trade;
        const auto ask = exchange.submitOrder(record.symbol,
            {trade.sell_order_id, Side::Sell, trade.price_ticks, trade.quantity});
        const auto buy = exchange.submitOrder(record.symbol,
            {trade.buy_order_id, Side::Buy, trade.price_ticks, trade.quantity});

        if (!ask || ask->status != SubmissionStatus::Accepted || !ask->trades.empty() ||
            !buy || buy->status != SubmissionStatus::Accepted || buy->trades.size() != 1)
        {
            cerr << "TEST " << test_number << " FAIL: Could not create trade for " << record.symbol << '\n';
            return false;
        }
    }

    // Copy the history so the snapshot is independent of the exchange.
    const auto before = exchange.tradeHistory();
    if (!sameTradeHistory(before, expected))
    {
        cerr << "TEST " << test_number << " FAIL: Incorrect full history before filtering\n";
        return false;
    }

    if (!sameTradeHistory(exchange.tradeHistory("AAPL"), {expected[0], expected[2]}) ||
        !sameTradeHistory(exchange.tradeHistory("MSFT"), {expected[1]}))
    {
        cerr << "TEST " << test_number << " FAIL: Incorrect filtered records or execution order\n";
        return false;
    }

    if (!exchange.tradeHistory("TSLA").empty())
    {
        cerr << "TEST " << test_number << " FAIL: Unknown stock TSLA has trade records\n";
        return false;
    }

    if (!exchange.tradeHistory("NVDA").empty())
    {
        cerr << "TEST " << test_number << " FAIL: Untraded stock NVDA has trade records\n";
        return false;
    }

    if (!sameTradeHistory(exchange.tradeHistory(), before))
    {
        cerr << "TEST " << test_number << " FAIL: Filtered retrieval changed the full history\n";
        return false;
    }

    cout << "PASS [" << test_number << "/" << number_of_tests << "]: testFilteredTradeHistory\n";
    return true;
}

// Test 9: Total executed quantity per stock
bool testTradedVolume()
{
    constexpr int test_number = 9;
    Exchange exchange;

    if (exchange.tradedVolume("AAPL") != 0)
    {
        cerr << "TEST " << test_number << " FAIL: Expected zero volume on an empty exchange\n";
        return false;
    }

    if (!exchange.addStock("AAPL") || !exchange.addStock("MSFT"))
    {
        cerr << "TEST " << test_number << " FAIL: Stock registration failed\n";
        return false;
    }

    const auto first_ask = exchange.submitOrder("AAPL", {901, Side::Sell, 100, 4});
    if (!first_ask || first_ask->status != SubmissionStatus::Accepted ||
        !first_ask->trades.empty() || exchange.tradedVolume("AAPL") != 0)
    {
        cerr << "TEST " << test_number << " FAIL: Unmatched AAPL ask should leave volume at zero\n";
        return false;
    }

    const auto first_buy = exchange.submitOrder("AAPL", {902, Side::Buy, 100, 4});
    if (!first_buy || first_buy->status != SubmissionStatus::Accepted ||
        first_buy->trades.size() != 1 || exchange.tradedVolume("AAPL") != 4)
    {
        cerr << "TEST " << test_number << " FAIL: Expected AAPL volume of 4 after one execution\n";
        return false;
    }

    if (exchange.tradedVolume("TSLA") != 0)
    {
        cerr << "TEST " << test_number << " FAIL: Expected zero volume for unregistered TSLA\n";
        return false;
    }

    if (exchange.tradedVolume("MSFT") != 0)
    {
        cerr << "TEST " << test_number << " FAIL: Expected zero volume for untraded MSFT\n";
        return false;
    }

    const auto msft_ask = exchange.submitOrder("MSFT", {903, Side::Sell, 200, 11});
    const auto msft_buy = exchange.submitOrder("MSFT", {904, Side::Buy, 200, 11});
    if (!msft_ask || msft_ask->status != SubmissionStatus::Accepted ||
        !msft_buy || msft_buy->status != SubmissionStatus::Accepted ||
        msft_buy->trades.size() != 1 || exchange.tradedVolume("MSFT") != 11 ||
        exchange.tradedVolume("AAPL") != 4)
    {
        cerr << "TEST " << test_number << " FAIL: Expected MSFT volume of 11 and AAPL volume of 4\n";
        return false;
    }

    const auto second_ask = exchange.submitOrder("AAPL", {905, Side::Sell, 105, 3});
    const auto third_ask = exchange.submitOrder("AAPL", {906, Side::Sell, 106, 2});
    if (!second_ask || second_ask->status != SubmissionStatus::Accepted ||
        !second_ask->trades.empty() ||
        !third_ask || third_ask->status != SubmissionStatus::Accepted ||
        !third_ask->trades.empty() || exchange.tradedVolume("AAPL") != 4)
    {
        cerr << "TEST " << test_number << " FAIL: Resting asks should leave AAPL volume at 4\n";
        return false;
    }

    // The buy fills 3 + 2 shares and leaves 3 of its 8 shares resting.
    const auto partial_buy = exchange.submitOrder("AAPL", {907, Side::Buy, 106, 8});
    if (!partial_buy || partial_buy->status != SubmissionStatus::Accepted ||
        partial_buy->trades.size() != 2 || partial_buy->resting_quantity != 3 ||
        exchange.tradedVolume("AAPL") != 9 || exchange.tradedVolume("MSFT") != 11)
    {
        cerr << "TEST " << test_number << " FAIL: Expected AAPL volume of 9 after two more fills\n";
        return false;
    }

    if (exchange.cancelOrder("AAPL", 907) != CancelStatus::Cancelled || exchange.tradedVolume("AAPL") != 9)
    {
        cerr << "TEST " << test_number << " FAIL: Cancelling the remainder should leave AAPL volume at 9\n";
        return false;
    }

    cout << "PASS [" << test_number << "/" << number_of_tests << "]: testTradedVolume\n";
    return true;
}

} // namespace end

int main()
{
    int passed = 0;

    passed += testAddStock();
    passed += testHasStock();
    passed += testStockCount();
    passed += testSubmitOrder();
    passed += testCancelOrder();
    passed += testFindOrderBook();
    passed += testTradeHistory();
    passed += testFilteredTradeHistory();
    passed += testTradedVolume();

    std::cout << "\nTest results: "
              << passed << "/" << number_of_tests
              << " passed\n";

    if (passed != number_of_tests)
    {
        return 1;
    }

    std::cout << "All comprehensive tests passed!\n";
    return 0;
}
