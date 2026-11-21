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
    constexpr int test_number = 1;
    const Order buy{1001, Side::Buy, 20025, 50};
    const Order sell{1002, Side::Sell, 20100, 20};
    const Order zero_quantity{1003, Side::Buy, 20025, 0};
    const Order negative_price{1004, Side::Sell, -100, 10};
    const Order negative_quantity{1005, Side::Buy, 20025, -5};
    const Order zero_id{0, Side::Buy, 20025, 10};

    if (!isValid(buy) || !isValid(sell))
    {
        cerr << "TEST "<< test_number << " FAIL: Expected both valid orders to pass validation\n";
        return false;
    }

    if (isValid(zero_quantity) || isValid(negative_quantity))
    {
        cerr << "TEST "<< test_number << " FAIL: Accepted a non-positive quantity\n";
        return false;
    }

    if (isValid(negative_price) || isValid(zero_id))
    {
        cerr << "TEST "<< test_number << " FAIL: Accepted a negative price or a zero order ID\n";
        return false;
    }

    cout << "PASS ["<<test_number <<"/" << number_of_tests << "]: testOrderValidation\n";
    return true;
}

// Test 2
bool testNotionalValue()
{
    constexpr int test_number = 2;
    const Order buy{1001, Side::Buy, 20025, 50};

    if (calculateNotional(buy) != 1'001'250)
    {
        cerr << "TEST "<< test_number << " FAIL: Expected a notional value of 1,001,250 ticks\n";
        return false;
    }

    cout << "PASS ["<<test_number <<"/" << number_of_tests << "]: testNotionalValue\n";
    return true;
}

// Test 3
bool testEmptyBook()
{
    constexpr int test_number = 3;
    OrderBook book;

    if (book.bestBid() || book.bestAsk())
    {
        cerr << "TEST "<< test_number << " FAIL: Empty book returned a best price\n";
        return false;
    }

    if (book.bestBidOrderId() || book.bestAskOrderId())
    {
        cerr << "TEST "<< test_number << " FAIL: Empty book returned a best order ID\n";
        return false;
    }

    cout << "PASS ["<<test_number <<"/" << number_of_tests << "]: testEmptyBook\n";
    return true;
}

// Test 4
bool testOrderInsertion()
{
    constexpr int test_number = 4;
    OrderBook book;
    const Order bid1{2001, Side::Buy, 10010, 10};
    const Order bid2{2002, Side::Buy, 10025, 20};
    const Order ask1{2003, Side::Sell, 10050, 10};
    const Order ask2{2004, Side::Sell, 10040, 20};

    if (!book.addOrder(bid1) || !book.addOrder(bid2) ||
        !book.addOrder(ask1) || !book.addOrder(ask2))
    {
        cerr << "TEST "<< test_number << " FAIL: Order insertion failed\n";
        return false;
    }

    if (book.bidCount() != 2 || book.askCount() != 2)
    {
        cerr << "TEST "<< test_number << " FAIL: Expected two bids and two asks\n";
        return false;
    }

    if (book.bestBid() != 10025 || book.bestAsk() != 10040)
    {
        cerr << "TEST "<< test_number << " FAIL: Expected best bid 10025 and best ask 10040\n";
        return false;
    }

    cout << "PASS ["<<test_number <<"/" << number_of_tests << "]: testOrderInsertion\n";
    return true;
}

// Test 5
bool testSameSideDuplicateIds()
{
    constexpr int test_number = 5;
    OrderBook book;
    const Order bid{2022, Side::Buy, 10040, 20};
    const Order ask{2023, Side::Sell, 10240, 50};
    const Order duplicate_bid{2022, Side::Buy, 10090, 10};
    const Order duplicate_ask{2023, Side::Sell, 10290, 30};

    if (!book.addOrder(bid) || !book.addOrder(ask))
    {
        cerr << "TEST "<< test_number << " FAIL: Could not insert the original bid and ask\n";
        return false;
    }

    const bool accepted_bid = book.addOrder(duplicate_bid);
    const bool accepted_ask = book.addOrder(duplicate_ask);

    if (accepted_bid || accepted_ask)
    {
        cerr << "TEST "<< test_number << " FAIL: Accepted a duplicate order ID on the same side\n";
        return false;
    }

    cout << "PASS ["<<test_number <<"/" << number_of_tests << "]: testSameSideDuplicateIds\n";
    return true;
}

// Test 6
bool testCrossSideDuplicateId()
{
    constexpr int test_number = 6;
    OrderBook book;
    const Order bid{5000, Side::Buy, 10040, 20};
    const Order duplicate_ask{5000, Side::Sell, 10100, 20};

    if (!book.addOrder(bid))
    {
        cerr << "TEST "<< test_number << " FAIL: Could not insert the original bid\n";
        return false;
    }

    if (book.addOrder(duplicate_ask))
    {
        cerr << "TEST "<< test_number << " FAIL: Accepted an ask with an existing bid ID\n";
        return false;
    }

    // The ID must still be rejected when its bid sits behind the best bid.
    const Order better_bid{12, Side::Buy, 10100, 50};
    const Order resting_ask{22, Side::Sell, 10200, 50};

    if (!book.addOrder(better_bid) || !book.addOrder(resting_ask))
    {
        cerr << "TEST "<< test_number << " FAIL: Could not set up the populated book\n";
        return false;
    }

    const auto original_ask_count = book.askCount();

    if (book.addOrder(duplicate_ask) || book.askCount() != original_ask_count)
    {
        cerr << "TEST "<< test_number << " FAIL: A cross-side duplicate must be rejected "
                "and leave the ask count unchanged\n";
        return false;
    }

    cout << "PASS ["<<test_number <<"/" << number_of_tests << "]: testCrossSideDuplicateId\n";
    return true;
}

// Test 7
bool testPriceTimePriority()
{
    constexpr int test_number = 7;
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
        cerr << "TEST "<< test_number << " FAIL: Order insertion failed\n";
        return false;
    }

    // At each best price, the earlier of the two tied orders has priority.
    if (book.bestBid() != 10100 || book.bestBidOrderId() != 12)
    {
        cerr << "TEST "<< test_number << " FAIL: Expected bid 12 at 10100 ticks to have priority\n";
        return false;
    }

    if (book.bestAsk() != 10200 || book.bestAskOrderId() != 22)
    {
        cerr << "TEST "<< test_number << " FAIL: Expected ask 22 at 10200 ticks to have priority\n";
        return false;
    }

    cout << "PASS ["<<test_number <<"/" << number_of_tests << "]: testPriceTimePriority\n";
    return true;
}

// Test 8
bool testBetterBidTakesPriority()
{
    constexpr int test_number = 8;
    OrderBook book;
    const Order original_bid{5000, Side::Buy, 10040, 20};
    const Order resting_ask{2023, Side::Sell, 10240, 50};
    const Order better_bid{15, Side::Buy, 11000, 50};

    if (!book.addOrder(original_bid) || !book.addOrder(resting_ask))
    {
        cerr << "TEST "<< test_number << " FAIL: Could not set up the resting orders\n";
        return false;
    }

    if (!book.addOrder(better_bid))
    {
        cerr << "TEST "<< test_number << " FAIL: Could not insert the better bid\n";
        return false;
    }

    if (book.bestBid() != 11000 || book.bestBidOrderId() != 15)
    {
        cerr << "TEST "<< test_number << " FAIL: Expected bid 15 at 11000 ticks to take priority\n";
        return false;
    }

    cout << "PASS ["<<test_number <<"/" << number_of_tests << "]: testBetterBidTakesPriority\n";
    return true;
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
    constexpr int test_number = 9;
    OrderBook book;

    // Insert two buy orders into the order book
    const Order order1{1001, Side::Buy, 20000, 50};
    const Order order2{1002, Side::Buy, 19900, 30};

    if (
        !book.addOrder(order1) ||
        !book.addOrder(order2))
    {
        cerr << "TEST "<< test_number << " FAIL: Order insertion failed\n";
        return false; // No point to continue if order insertion fails
    }

    bool passed = true;

    // Attempt to cancel order 1001
    if (!book.cancelOrder(order1.id))
    {
        cerr << "TEST "<< test_number << " FAIL: Order cancellation unsuccessful\n";
        passed = false;
    }

    if (book.getBids().size() != 1)
    {
        cerr << "TEST "<< test_number << " FAIL: Expected exactly one resting bid\n";
        return false; // Immediately return false to prevent out-of-range
    }

    if (
        book.getBids()[0].id != 1002 ||
        book.getBids()[0].price_ticks != 19900 ||
        book.getBids()[0].quantity != 30)
    {
        cerr << "TEST "<< test_number << " FAIL: Incorrect details for resting bid\n";
        passed = false;
    }

    if (passed)
    {
        cout << "PASS ["<<test_number <<"/" << number_of_tests << "]: testCancelBuyOrder\n";
    }
    
    return passed;
}

// Test 10
bool testCancelSellOrder()
    // Expect:
    //  cancelOrder() returns true and 2002 is cancelled
    //  Ask count becomes 1
    //  Best ask remains as 20,100 ticks (order 2001)
{
    constexpr int test_number = 10;
    OrderBook book;

    // Insert two sell orders into the order book
    const Order order1{2001, Side::Sell, 20100, 40};
    const Order order2{2002, Side::Sell, 20200, 60};

    if (
        !book.addOrder(order1) ||
        !book.addOrder(order2))
    {
        cerr << "TEST "<< test_number << " FAIL: Order insertion failed\n";
        return false; // No point to continue if order insertion fails
    }

    bool passed = true;

    // Attempt to cancel order 2002
    if (!book.cancelOrder(order2.id))
    {
        cerr << "TEST "<< test_number << " FAIL: Order cancellation unsuccessful\n";
        passed = false;
    }

    if (book.getAsks().size() != 1)
    {
        cerr << "TEST "<< test_number << " FAIL: Expected exactly one resting ask\n";
        return false; // Immediately return false to prevent out-of-range
    }

    if (
        book.getAsks()[0].id != 2001 ||
        book.getAsks()[0].price_ticks != 20100 ||
        book.getAsks()[0].quantity != 40)
    {
        cerr << "TEST "<< test_number << " FAIL: Incorrect details for resting bid\n";
        passed = false;
    }

    if (passed)
    {
        cout << "PASS ["<<test_number <<"/" << number_of_tests << "]: testCancelSellOrder\n";
    }
    
    return passed;
}

// Test 11
bool testCancelNonexistentOrder()
    // Expect:
    //  cancelOrder() returns false
    //  Ask count remains unchanged
    //  Bid count remains unchanged
    //  The original order remains in the order book
{
    constexpr int test_number = 11;
    OrderBook book;

    // Insert buy order into the order book
    const Order order{1001, Side::Buy, 20000, 50};

    if (!book.addOrder(order))
    {
        cerr << "TEST "<< test_number << " FAIL: Order insertion failed\n";
        return false; // No point to continue if order insertion fails
    }

    bool passed = true;

    // Attempt to cancel a nonexistent order
    if (book.cancelOrder(9999))
    {
        cerr << "TEST "<< test_number << " FAIL: Expected unsuccessful order cancellation\n";
        passed = false;
    }

    if (!book.getAsks().empty())
    {
        cerr << "TEST "<< test_number << " FAIL: Expected zero resting asks\n";
        return false; // Immediately return false to prevent out-of-range
    }

    if (book.getBids().size() != 1)
    {
        cerr << "TEST "<< test_number << " FAIL: Expected exactly one resting bid\n";
        return false; // Immediately return false to prevent out-of-range
    }

    if (
        book.getBids()[0].id != 1001 ||
        book.getBids()[0].price_ticks != 20000 ||
        book.getBids()[0].quantity != 50)
    {
        cerr << "TEST "<< test_number << " FAIL: Incorrect details for resting bid\n";
        passed = false;
    }

    if (passed)
    {
        cout << "PASS ["<<test_number <<"/" << number_of_tests << "]: testCancelNonexistentOrder\n";
    }
    
    return passed;
}

// Test 12
bool testCancelSameOrderTwice()
    // Expect:
    //  cancelOrder() returns true the first time
    //  cancelOrder() returns false the second time
    //  The bids book is empty after both attempts
    //  The asks book remains unchanged (empty)
{
    constexpr int test_number = 12;
    OrderBook book;

    // Insert buy order into the order book
    const Order order{1001, Side::Buy, 20000, 50};

    if (!book.addOrder(order))
    {
        cerr << "TEST "<< test_number << " FAIL: Order insertion failed\n";
        return false; // No point to continue if order insertion fails
    }

    bool passed = true;

    if (!book.cancelOrder(order.id))
    {
        cerr << "TEST "<< test_number << " FAIL: Expected successful order cancellation\n";
        passed = false;
    }

    if (!book.getAsks().empty())
    {
        cerr << "TEST "<< test_number << " FAIL: Expected zero resting asks\n";
        return false; // Immediately return false to prevent out-of-range
    }

    if (!book.getBids().empty())
    {
        cerr << "TEST "<< test_number << " FAIL: Expected zero resting bids\n";
        return false; // Immediately return false to prevent out-of-range
    }

    // Attempt to cancel the same order again
    if (book.cancelOrder(order.id))
    {
        cerr << "TEST "<< test_number << " FAIL: Expected unsuccessful order cancellation (already cancelled)\n";
        passed = false;
    }

    if (passed)
    {
        cout << "PASS ["<<test_number <<"/" << number_of_tests << "]: testCancelSameOrderTwice\n";
    }
    
    return passed;
}

// Test 13
bool testCancelPartialFillOrder()
    // Expect:
    //  The original trade contains 40 shares
    //  cancelOrder() returns true
    //  No sell orders remain in the book
    //  The previous execution is not reversed
{
    constexpr int test_number = 13;
    bool passed = true;
    
    OrderBook book;

    const Order order1{2001, Side::Sell, 20100, 100};
    const Order order2{1001, Side::Buy, 20100, 40};

    // Use submitOrder() to create a partial execution
    const SubmissionResult result1 = book.submitOrder(order1); // Should get rested
    const SubmissionResult result2 = book.submitOrder(order2); // Should get partially filled

    if (
        result1.status != SubmissionStatus::Accepted ||
        result2.status != SubmissionStatus::Accepted)
    {
        cerr << "TEST "<< test_number << " FAIL: Order submissions failed\n";
        return false; // No point to continue if submission fails
    }

    // Expect exactly one trade
    if (result2.trades.size() != 1)
    {
        cerr << "TEST "<< test_number << " FAIL: Expected exactly one trade\n";
        return false;
    }
    else if (
        result2.trades[0].buy_order_id != 1001 ||
        result2.trades[0].sell_order_id != 2001 ||
        result2.trades[0].price_ticks != 20100 ||
        result2.trades[0].quantity != 40)
    {
        cerr << "TEST "<< test_number << " FAIL: Incorrect trade details\n";
        passed = false;
    }

    if (!book.getBids().empty())
    {
        cerr << "TEST "<< test_number << " FAIL: Expected zero resting bids\n";
        return false; // No point to continue    
    }

    if (book.getAsks().size() != 1)
    {
        cerr << "TEST "<< test_number << " FAIL: Expected exactly one resting ask\n";
        return false; // No point to continue      
    }
    else if (
        book.getAsks()[0].id != 2001 ||
        book.getAsks()[0].price_ticks != 20100 ||
        book.getAsks()[0].quantity != 60)
    {
        cerr << "TEST "<< test_number << " FAIL: Resting ask order details incorrect\n";
        passed = false;         
    }

    // Cancel the partially filled resting ask
    if (!book.cancelOrder(order1.id))
    {
        cerr << "TEST "<< test_number << " FAIL: Expected successful order cancellation\n";
        passed = false;
    }

    // Now the asks book should also be empty
    if (!book.getAsks().empty())
    {
        cerr << "TEST "<< test_number << " FAIL: Expected exactly zero resting asks after cancellation\n";
        passed = false;    
    }

    // Check that previous execution (trade) is not reversed
    if (result2.trades[0].quantity != 40)
    {
        cerr << "TEST "<< test_number << " FAIL: Original trade altered\n";
        passed = false;  
    }

    if (passed)
    {
        cout << "PASS ["<<test_number <<"/" << number_of_tests << "]: testCancelPartialFillOrder\n";
    }
    
    return passed;
}

// TODO: Test 14
bool testPreserveFIFOCancel()
    // Expect:
    //  Order 1001 is filled
    //  Order 1002 is cancelled and thus not filled
    //  Order 1003 is partially filled
{
    constexpr int test_number = 14;
    bool passed = true;
    
    OrderBook book;

    // Add three buy orders with the same price
    const Order order1{1001, Side::Buy, 20000, 10};
    const Order order2{1002, Side::Buy, 20000, 10};
    const Order order3{1003, Side::Buy, 20000, 10};

    if (
        !book.addOrder(order1) ||
        !book.addOrder(order2) ||
        !book.addOrder(order3))
    {
        cerr << "TEST "<< test_number << " FAIL: Order insertion failed\n";
        return false; // No point to continue if order insertion fails  
    }

    // Cancel order 1002
    if (!book.cancelOrder(order2.id))
    {
        cerr << "TEST "<< test_number << " FAIL: Order cancellation failed\n";
        passed = false;
    }

    // Check that only two resting bids remain (i.e. that 1002 was properly cancelled)
    if (book.getBids().size() != 2)
    {
        cerr << "TEST "<< test_number << " FAIL: Expected exactly two resting bids (after cancellation)\n";
        passed = false;  
    }

    // Submit a valid sell order for 15 shares
    const Order order4{2001, Side::Sell, 19900, 15};
    const SubmissionResult result = book.submitOrder(order4);

    if (
        result.status != SubmissionStatus::Accepted)
    {
        cerr << "TEST "<< test_number << " FAIL: Order submission failed\n";
        return false; // No point to continue if submission fails
    }

    // Expect exactly two trades
    if (result.trades.size() != 2)
    {
        cerr << "TEST "<< test_number << " FAIL: Expected exactly two trades\n";
        passed = false;       
    }
    else if (
        result.trades[0].buy_order_id != 1001 ||
        result.trades[0].sell_order_id != 2001 ||
        result.trades[0].price_ticks != 20000 ||
        result.trades[0].quantity != 10 ||
        result.trades[1].buy_order_id != 1003 ||
        result.trades[1].sell_order_id != 2001 ||
        result.trades[1].price_ticks != 20000 ||
        result.trades[1].quantity != 5)
    {
        cerr << "TEST "<< test_number << " FAIL: Trade details incorrect\n";
        passed = false;          
    }

    if (!book.getAsks().empty())
    {
        cerr << "TEST "<< test_number << " FAIL: Expected zero resting trades\n";
        passed = false;  
    }

    if (book.getBids().size() != 1)
    {
        cerr << "TEST "<< test_number << " FAIL: Expected exactly one resting bid (after trades)\n";
        passed = false;  
    }
    else if (
        book.getBids()[0].id != 1003 ||
        book.getBids()[0].price_ticks != 20000 ||
        book.getBids()[0].quantity != 5) // 1003 should retain 5 shares
    {
        cerr << "TEST "<< test_number << " FAIL: Incorrect resting bid order details\n";
        passed = false;  
    }

    if (passed)
    {
        cout << "PASS ["<<test_number <<"/" << number_of_tests << "]: testPreserveFIFOCancel\n";
    }
    
    return passed;
}
} // namespace end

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
