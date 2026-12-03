#include "exchange/OrderBook.hpp"
#include "exchange/Exchange.hpp"
#include <iostream>

namespace
{
using namespace exchange;
using std::cerr;
using std::cout;

constexpr int number_of_tests = 1;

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

} // namespace end

int main()
{
    int passed = 0;

    passed += testAddStock();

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
