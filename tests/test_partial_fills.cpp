#include "exchange/Order.hpp"
#include "exchange/OrderBook.hpp"
#include "exchange/SubmissionResult.hpp"
#include <iostream>

using std::cout;
using std::cerr;

using namespace exchange;

bool testInvalidQuantity()
{
    OrderBook book;

    const Order incoming{1001, Side::Buy, 100, 0};
    const auto result = book.submitOrder(incoming);

    bool passed = true;

    if (result.status != SubmissionStatus::RejectedInvalid)
    {
        cerr << "FAIL: Order not rejected\n";
        passed = false;
    }

    if (!result.trades.empty())
    {
        cerr << "FAIL: Trades vector not empty\n";
        passed = false;
    }

    if (result.resting_quantity != 0)
    {
        cerr << "FAIL: Resting quantity not zero\n";
        passed = false;
    }

    if (!book.getBids().empty() || !book.getAsks().empty())
    {
        cerr << "FAIL: Order book not empty\n";
        passed = false;
    }

    if (passed)
    {
        cerr << "PASS: testInvalid Quantity\n";
    }

    return passed;
}

// testInvalidPrice()
// testDuplicateID()
// testBuyEmptyBook()
// testSellEmptyBook()
// testBuyNoMatch()
// testSellNoMatch()
// testFullBuyMatch()
// testFullSellMatch()
// testPartialRestingFill()
// testFIFO()
// testMultiplePriceLevels()

int main()
{
    // Test 1: Reject incoming orders with quantity 0.
    {
        if (!testInvalidQuantity())
        {
            cerr << "Partial fill tests FAILED\n";
            return 1;
        }
    }

    // Test 2: Reject incoming orders with price 0.

    // Test 3: Reject an order with a duplicate ID.

    // Test 4: An empty book cannot execute a trade (BUY).

    // Test 5: An empty book cannot execute a trade (SELL).

    // Test 6: BUY accepted but no trade as price is below best ask.

    // Test 7: SELL accepted but no trade as price is above best bid.

    // Test 8: BUY fully matches one ask. Both orders should be removed.

    // Test 9: SELL fully matches one bid. Both orders should be removed.

    // Test 10: New order is smaller than resting order so resting order's quantity is reduced.

    // Test 11: Multiple resting orders at the same price; expect correct FIFO execution order. 

    // Test 12: Incoming order crosses multiple price levels; expect multiple trades. 

    cout << "All partial fill tests passed!\n";

    return 0;
}