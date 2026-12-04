#include "exchange/OrderBook.hpp"
#include "exchange/Exchange.hpp"
#include <iostream>

namespace
{
using namespace exchange;
using std::cerr;
using std::cout;

constexpr int number_of_tests = 3;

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

} // namespace end

int main()
{
    int passed = 0;

    passed += testAddStock();
    passed += testHasStock();
    passed += testStockCount();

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
