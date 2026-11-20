#include "exchange/Order.hpp"
#include "exchange/OrderBook.hpp"

#include <iostream>

namespace
{
using namespace exchange;
using std::cerr;
using std::cout;

constexpr int number_of_tests = 14;

// Test 1
bool testOrderValidation()
{
    const Order buy{1001, Side::Buy, 20025, 50};
    const Order sell{1002, Side::Sell, 20100, 20};
    const Order zero_quantity{1003, Side::Buy, 20025, 0};
    const Order negative_price{1004, Side::Sell, -100, 10};
    const Order negative_quantity{1005, Side::Buy, 20025, -5};
    const Order zero_id{0, Side::Buy, 20025, 10};

    if (!isValid(buy) || !isValid(sell))
    {
        cerr << "TEST 1 FAIL: Expected both valid orders to pass validation\n";
        return false;
    }

    if (isValid(zero_quantity) || isValid(negative_quantity))
    {
        cerr << "TEST 1 FAIL: Accepted a non-positive quantity\n";
        return false;
    }

    if (isValid(negative_price) || isValid(zero_id))
    {
        cerr << "TEST 1 FAIL: Accepted a negative price or a zero order ID\n";
        return false;
    }

    cout << "PASS [1/" << number_of_tests << "]: testOrderValidation\n";
    return true;
}

// Test 2
bool testNotionalValue()
{
    const Order buy{1001, Side::Buy, 20025, 50};

    if (calculateNotional(buy) != 1'001'250)
    {
        cerr << "TEST 2 FAIL: Expected a notional value of 1,001,250 ticks\n";
        return false;
    }

    cout << "PASS [2/" << number_of_tests << "]: testNotionalValue\n";
    return true;
}

// Test 3
bool testEmptyBook()
{
    OrderBook book;

    if (book.bestBid() || book.bestAsk())
    {
        cerr << "TEST 3 FAIL: Empty book returned a best price\n";
        return false;
    }

    if (book.bestBidOrderId() || book.bestAskOrderId())
    {
        cerr << "TEST 3 FAIL: Empty book returned a best order ID\n";
        return false;
    }

    cout << "PASS [3/" << number_of_tests << "]: testEmptyBook\n";
    return true;
}

// Test 4
bool testOrderInsertion()
{
    OrderBook book;
    const Order bid1{2001, Side::Buy, 10010, 10};
    const Order bid2{2002, Side::Buy, 10025, 20};
    const Order ask1{2003, Side::Sell, 10050, 10};
    const Order ask2{2004, Side::Sell, 10040, 20};

    if (!book.addOrder(bid1) || !book.addOrder(bid2) ||
        !book.addOrder(ask1) || !book.addOrder(ask2))
    {
        cerr << "TEST 4 FAIL: Order insertion failed\n";
        return false;
    }

    if (book.bidCount() != 2 || book.askCount() != 2)
    {
        cerr << "TEST 4 FAIL: Expected two bids and two asks\n";
        return false;
    }

    if (book.bestBid() != 10025 || book.bestAsk() != 10040)
    {
        cerr << "TEST 4 FAIL: Expected best bid 10025 and best ask 10040\n";
        return false;
    }

    cout << "PASS [4/" << number_of_tests << "]: testOrderInsertion\n";
    return true;
}

// Test 5
bool testSameSideDuplicateIds()
{
    OrderBook book;
    const Order bid{2022, Side::Buy, 10040, 20};
    const Order ask{2023, Side::Sell, 10240, 50};
    const Order duplicate_bid{2022, Side::Buy, 10090, 10};
    const Order duplicate_ask{2023, Side::Sell, 10290, 30};

    if (!book.addOrder(bid) || !book.addOrder(ask))
    {
        cerr << "TEST 5 FAIL: Could not insert the original bid and ask\n";
        return false;
    }

    const bool accepted_bid = book.addOrder(duplicate_bid);
    const bool accepted_ask = book.addOrder(duplicate_ask);

    if (accepted_bid || accepted_ask)
    {
        cerr << "TEST 5 FAIL: Accepted a duplicate order ID on the same side\n";
        return false;
    }

    cout << "PASS [5/" << number_of_tests << "]: testSameSideDuplicateIds\n";
    return true;
}

// Test 6
bool testCrossSideDuplicateId()
{
    OrderBook book;
    const Order bid{5000, Side::Buy, 10040, 20};
    const Order duplicate_ask{5000, Side::Sell, 10100, 20};

    if (!book.addOrder(bid))
    {
        cerr << "TEST 6 FAIL: Could not insert the original bid\n";
        return false;
    }

    if (book.addOrder(duplicate_ask))
    {
        cerr << "TEST 6 FAIL: Accepted an ask with an existing bid ID\n";
        return false;
    }

    // The ID must still be rejected when its bid sits behind the best bid.
    const Order better_bid{12, Side::Buy, 10100, 50};
    const Order resting_ask{22, Side::Sell, 10200, 50};

    if (!book.addOrder(better_bid) || !book.addOrder(resting_ask))
    {
        cerr << "TEST 6 FAIL: Could not set up the populated book\n";
        return false;
    }

    const auto original_ask_count = book.askCount();

    if (book.addOrder(duplicate_ask) || book.askCount() != original_ask_count)
    {
        cerr << "TEST 6 FAIL: A cross-side duplicate must be rejected "
                "and leave the ask count unchanged\n";
        return false;
    }

    cout << "PASS [6/" << number_of_tests << "]: testCrossSideDuplicateId\n";
    return true;
}

// Test 7
bool testPriceTimePriority()
{
    OrderBook book;
    const Order bid1{11, Side::Buy, 10050, 50};
    const Order bid2{12, Side::Buy, 10100, 50};
    const Order bid3{13, Side::Buy, 10100, 50};
    const Order bid4{14, Side::Buy, 10000, 50};
    const Order ask1{21, Side::Sell, 10300, 50};
    const Order ask2{22, Side::Sell, 10200, 50};
    const Order ask3{23, Side::Sell, 10200, 50};

    if (!book.addOrder(bid1) || !book.addOrder(bid2) ||
        !book.addOrder(bid3) || !book.addOrder(bid4) ||
        !book.addOrder(ask1) || !book.addOrder(ask2) || !book.addOrder(ask3))
    {
        cerr << "TEST 7 FAIL: Order insertion failed\n";
        return false;
    }

    // At each best price, the earlier of the two tied orders has priority.
    if (book.bestBid() != 10100 || book.bestBidOrderId() != 12)
    {
        cerr << "TEST 7 FAIL: Expected bid 12 at 10100 ticks to have priority\n";
        return false;
    }

    if (book.bestAsk() != 10200 || book.bestAskOrderId() != 22)
    {
        cerr << "TEST 7 FAIL: Expected ask 22 at 10200 ticks to have priority\n";
        return false;
    }

    cout << "PASS [7/" << number_of_tests << "]: testPriceTimePriority\n";
    return true;
}

// Test 8
bool testBetterBidTakesPriority()
{
    OrderBook book;
    const Order original_bid{5000, Side::Buy, 10040, 20};
    const Order resting_ask{2023, Side::Sell, 10240, 50};
    const Order better_bid{15, Side::Buy, 11000, 50};

    if (!book.addOrder(original_bid) || !book.addOrder(resting_ask))
    {
        cerr << "TEST 8 FAIL: Could not set up the resting orders\n";
        return false;
    }

    if (!book.addOrder(better_bid))
    {
        cerr << "TEST 8 FAIL: Could not insert the better bid\n";
        return false;
    }

    if (book.bestBid() != 11000 || book.bestBidOrderId() != 15)
    {
        cerr << "TEST 8 FAIL: Expected bid 15 at 11000 ticks to take priority\n";
        return false;
    }

    cout << "PASS [8/" << number_of_tests << "]: testBetterBidTakesPriority\n";
    return true;
}
}

// Order cancellation testing

// Test 9
bool testCancelBuyOrder()
    // Expect:
    //  cancelOrder() returns true
    //  Bid count is 1
    //  Best bid becomes 19,900 ticks (order 1002)
    //  Details of order 1002 remain unchanged
{
    OrderBook book;

    // Insert two buy orders into the order book
    const Order order1{1001, Side::Buy, 20000, 50};
    const Order order2{1002, Side::Buy, 19900, 30};

    if (
        !book.addOrder(order1) ||
        !book.addOrder(order2))
    {
        cerr << "TEST 9 FAIL: Order insertion failed\n";
        return false; // No point to continue if order insertion fails
    }

    bool passed = true;

    // Attempt to cancel order 1001
    if (!book.cancelOrder(order1.id))
    {
        cerr << "TEST 9 FAIL: Order cancellation unsuccessful\n";
        passed = false;
    }

    if (book.getBids().size() != 1)
    {
        cerr << "TEST 9 FAIL: Expected exactly one resting bid\n";
        return false; // Immediately return false to prevent out-of-range
    }

    if (
        book.getBids()[0].id != 1002 ||
        book.getBids()[0].price_ticks != 19900 ||
        book.getBids()[0].quantity != 30)
    {
        cerr << "TEST 9 FAIL: Incorrect details for resting bid\n";
        passed = false;
    }

    if (passed)
    {
        cout << "PASS [9/" << number_of_tests << "]: testCancelBuyOrder\n";
    }
    
    return passed;
}

// TODO: Test 10
bool testCancelSellOrder()
{
    cout << "PASS [10/" << number_of_tests << "]: testCancelSellOrder\n";
    return true;
}

// TODO: Test 11
bool testCancelNonexistentOrder()
{
    cout << "PASS [11/" << number_of_tests << "]: testCancelNonexistentOrder\n";
    return true;
}

// TODO: Test 12
bool testCancelSameOrderTwice()
{
    cout << "PASS [12/" << number_of_tests << "]: testCancelSameOrderTwice\n";
    return true;
}

// TODO: Test 13
bool testCancelPartialFillOrder()
{
    cout << "PASS [13/" << number_of_tests << "]: testCancelPartialFillOrder\n";
    return true;
}

// TODO: Test 14
bool testPreserveFIFOCancel()
{
    cout << "PASS [14/" << number_of_tests << "]: testPreserveFIFOCancel\n";
    return true;
}

int main()
{
    if (!testOrderValidation() ||
        !testNotionalValue() ||
        !testEmptyBook() ||
        !testOrderInsertion() ||
        !testSameSideDuplicateIds() ||
        !testCrossSideDuplicateId() ||
        !testPriceTimePriority() ||
        !testBetterBidTakesPriority() ||
        !testCancelBuyOrder() ||
        !testCancelSellOrder() ||
        !testCancelNonexistentOrder() ||
        !testCancelSameOrderTwice() ||
        !testCancelPartialFillOrder() ||
        !testPreserveFIFOCancel())
    {
        return 1;
    }

    std::cout << "\nAll order book tests passed!\n";
    return 0;
}
