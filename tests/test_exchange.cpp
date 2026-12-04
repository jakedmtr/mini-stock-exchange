#include "exchange/OrderBook.hpp"
#include "exchange/Exchange.hpp"
#include <iostream>

namespace
{
using namespace exchange;
using std::cerr;
using std::cout;

constexpr int number_of_tests = 4;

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

} // namespace end

int main()
{
    int passed = 0;

    passed += testAddStock();
    passed += testHasStock();
    passed += testStockCount();
    passed += testSubmitOrder();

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
