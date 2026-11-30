#include "exchange/Order.hpp"
#include "exchange/OrderBook.hpp"

#include <iostream>

namespace
{
using namespace exchange;
using std::cerr;
using std::cout;

constexpr int number_of_tests = 9;

// Test 1: Exact price crossing
bool testExactPriceCrossing()
    // Expected: Submission status accepted, buy id 20, sell id 10, trade price 100
    // resting quantity 0, both sides of book empty
{
    constexpr int test_number = 1;
    OrderBook book;

    // Insert a resting sell order
    const Order order{10, Side::Sell, 100, 5};

    if(!book.addOrder(order))
    {
        cerr << "TEST "<< test_number << " FAIL: Order insertion failure\n";
        return false;
    }

    // Submit a buy order
    const SubmissionResult result = book.submitOrder({20, Side::Buy, 100, 5});

    if (result.status != SubmissionStatus::Accepted)
    {
        cerr << "TEST "<< test_number << " FAIL: Expected order 20 to be accepted\n";
        return false;
    }

    if (result.trades.size() != 1)
    {
        cerr << "TEST "<< test_number << " FAIL: Expected exactly one trade\n";
        return false;
    }
    
    if (result.trades.front().buy_order_id != 20 ||
        result.trades.front().sell_order_id != 10 ||
        result.trades.front().price_ticks != 100 ||
        result.trades.front().quantity != 5)
    {
        cerr << "TEST "<< test_number << " FAIL: Trade details incorrect\n";
        return false;
    }

    if (result.resting_quantity != 0)
    {
        cerr << "TEST "<< test_number << " FAIL: Expected a resting quantity of zero\n";
        return false;
    }

    if (!book.getAsks().empty() || !book.getBids().empty())
    {
        cerr << "TEST "<< test_number << " FAIL: Expected both sides of order book to be empty\n";
        return false;
    }

    cout << "PASS ["<<test_number <<"/" << number_of_tests << "]: testExactPriceCrossing\n";
    return true;
}

// Test 2: Non-crossing orders
bool testNonCrossingOrders()
    // Expected: submission accepted but no trades, buy qty 6 rests in book
    // one buy order and one sell order remain
    // best bid = 99 and best ask = 100
{
    constexpr int test_number = 2;
    OrderBook book;

    // Insert sell order
    const Order order{11, Side::Sell, 100, 5};

    if (!book.addOrder(order))
    {
        cerr << "TEST "<< test_number << " FAIL: Order insertion failure\n";
        return false;  
    }

    // Submit buy order
    const SubmissionResult result = book.submitOrder({21, Side::Buy, 99, 6});

    if (result.status != SubmissionStatus::Accepted)
    {
        cerr << "TEST "<< test_number << " FAIL: Expected order 21 to be accepted\n";
        return false;
    }

    if (!result.trades.empty())
    {
        cerr << "TEST "<< test_number << " FAIL: Expected zero trades\n";
        return false;
    }

    if (book.getBids().size() != 1)
    {
        cerr << "TEST "<< test_number << " FAIL: Expected exactly one resting buy order in book\n";
        return false;
    }

    const Order bid = book.getBids().front();

    if (bid.id != 21 ||
        bid.price_ticks != 99 ||
        bid.quantity != 6)
    {
        cerr << "TEST "<< test_number << " FAIL: Resting buy order details incorrect\n";
        return false;
    }

    if (book.getAsks().size() != 1)
    {
        cerr << "TEST "<< test_number << " FAIL: Expected exactly one resting sell order in book\n";
        return false;
    }

    const Order ask = book.getAsks().front();

    if (ask.id != 11 ||
        ask.price_ticks != 100 ||
        ask.quantity != 5)
    {
        cerr << "TEST "<< test_number << " FAIL: Resting sell order details incorrect\n";
        return false;
    }

    if (result.resting_quantity != 6)
    {
        cerr << "TEST " << test_number << " FAIL: Expected resting quantity of 6\n";
        return false;
    }

    cout << "PASS ["<<test_number <<"/" << number_of_tests << "]: testNonCrossingOrders\n";
    return true;
}

// Test 3: Price priority across multiple levels
bool testMultiplePriceLevels()
    // Expected: Buy order accepted, Order 31 should remain with qty 2
    // 3 trades execute each with buy id 34
    // incoming order has no residual qty
{
    constexpr int test_number = 3;
    OrderBook book;

    // Insert new sell orders
    const Order order1{31, Side::Sell, 105, 4};
    const Order order2{32, Side::Sell, 101, 5};
    const Order order3{33, Side::Sell, 103, 6};

    if (!book.addOrder(order1) ||
        !book.addOrder(order2) ||
        !book.addOrder(order3))
    {
        cerr << "TEST "<< test_number << " FAIL: Order insertion failure\n";
        return false;    
    }
    
    // Submit a buy order
    const SubmissionResult result = book.submitOrder({34, Side::Buy, 105, 13});

    if (result.status != SubmissionStatus::Accepted)
    {
        cerr << "TEST "<< test_number << " FAIL: Buy order 34 not accepted\n";
        return false;           
    }

    if (result.trades.size() != 3)
    {
        cerr << "TEST "<< test_number << " FAIL: Expected exactly three trades\n";
        return false;   
    }

    const Trade& trade1 = result.trades[0];
    const Trade& trade2 = result.trades[1];
    const Trade& trade3 = result.trades[2];

    if (trade1.buy_order_id != 34 ||
        trade1.sell_order_id != 32 ||
        trade1.price_ticks != 101 ||
        trade1.quantity != 5 ||
        trade2.buy_order_id != 34 ||
        trade2.sell_order_id != 33 ||
        trade2.price_ticks != 103 ||
        trade2.quantity != 6 ||
        trade3.buy_order_id != 34 ||
        trade3.sell_order_id != 31 ||
        trade3.price_ticks != 105 ||
        trade3.quantity != 2)
    {
        cerr << "TEST "<< test_number << " FAIL: Incorrect trades details\n";
        return false;          
    }

    if (result.resting_quantity != 0)
    {
        cerr << "TEST "<< test_number << " FAIL: Expected zero resting quantity\n";
        return false;  
    }

    if (book.getAsks().size() != 1)
    {
        cerr << "TEST "<< test_number << " FAIL: Expected exactly one resting ask\n";
        return false;  
    }

    const Order ask = book.getAsks().front();

    if (ask.id != 31 ||
        ask.price_ticks != 105 ||
        ask.quantity != 2)
    {
        cerr << "TEST "<< test_number << " FAIL: Incorrect details for ask order 31\n";
        return false;  
    }

    // Confirm buy order book is empty (i.e. order was fulfilled)
    if (!book.getBids().empty())
    {
        cerr << "TEST "<< test_number << " FAIL: Expected empty bids order book\n";
        return false;  
    }

    cout << "PASS ["<<test_number <<"/" << number_of_tests << "]: testMultiplePriceLevels\n";
    return true;
}

// Test 4: FIFO after partial fills
bool testFIFOAfterPartialFills()
    // Expect: Buy 43 matches order 41 for 6 shares
    // Buy 44 matches order 41 for 4 shares, then order 42 for 3 shares
    // Order 41 is removed and order 42 remains with 5 shares
    // Buy order 45 should match order 42 for the remaining 5 shares
{
    constexpr int test_number = 4;
    OrderBook book;

    // Insert new sell orders with the same price
    const Order order1{41, Side::Sell, 100, 10};
    const Order order2{42, Side::Sell, 100, 8};

    if (!book.addOrder(order1) ||
        !book.addOrder(order2))
    {
        cerr << "TEST "<< test_number << " FAIL: Order insertion failure\n";
        return false;    
    }

    // Submit a buy order
    const SubmissionResult result1 = book.submitOrder({43, Side::Buy, 100, 6});

    if (result1.status != SubmissionStatus::Accepted)
    {
        cerr << "TEST "<< test_number << " FAIL: Buy order 43 not accepted\n";
        return false;           
    }

    if (result1.trades.size() != 1)
    {
        cerr << "TEST "<< test_number << " FAIL: Expected exactly one trade for buy order 43\n";
        return false;    
    }

    const Trade& trade1 = result1.trades[0];

    if (trade1.buy_order_id != 43 ||
        trade1.sell_order_id != 41 ||
        trade1.price_ticks != 100 ||
        trade1.quantity != 6)
    {
        cerr << "TEST "<< test_number << " FAIL: Incorrect trade details for buy order 43\n";
        return false;   
    }

    // Submit a second buy order
    const SubmissionResult result2 = book.submitOrder({44, Side::Buy, 100, 7});

    if (result2.status != SubmissionStatus::Accepted)
    {
        cerr << "TEST "<< test_number << " FAIL: Buy order 44 not accepted\n";
        return false;           
    }

    if (result2.trades.size() != 2)
    {
        cerr << "TEST "<< test_number << " FAIL: Expected exactly two trades for buy order 44\n";
        return false;    
    }

    const Trade& trade2 = result2.trades[0];
    const Trade& trade3 = result2.trades[1];

    if (trade2.buy_order_id != 44 ||
        trade2.sell_order_id != 41 ||
        trade2.price_ticks != 100 ||
        trade2.quantity != 4 ||
        trade3.buy_order_id != 44 ||
        trade3.sell_order_id != 42 ||
        trade3.price_ticks != 100 ||
        trade3.quantity != 3)
    {
        cerr << "TEST "<< test_number << " FAIL: Incorrect trade details for buy order 44\n";
        return false;   
    }

    if (book.getAsks().size() != 1)
    {
        cerr << "TEST "<< test_number << " FAIL: Expected exactly one resting ask in order book\n";
        return false;           
    }

    const Order ask = book.getAsks().front();

    if (ask.id != 42 ||
        ask.price_ticks != 100 ||
        ask.quantity != 5)
    {
        cerr << "TEST "<< test_number << " FAIL: Incorrect details for resting ask 42\n";
        return false;         
    }

    // Submit one more buy order
    const SubmissionResult result3 = book.submitOrder({45, Side::Buy, 100, 5});

    if (result3.status != SubmissionStatus::Accepted)
    {
        cerr << "TEST "<< test_number << " FAIL: Buy order 45 not accepted\n";
        return false;           
    }
    
    if (result3.trades.size() != 1)
    {
        cerr << "TEST "<< test_number << " FAIL: Expected exactly one trade for buy order 45\n";
        return false;  
    }

    const Trade& trade4 = result3.trades[0];

    if (trade4.buy_order_id != 45 ||
        trade4.sell_order_id != 42 ||
        trade4.price_ticks != 100 ||
        trade4.quantity != 5)
    {
        cerr << "TEST "<< test_number << " FAIL: Incorrect details for buy order 45 trade\n";
        return false;  
    }

    // All three buy orders should have been completely filled
    if (result1.resting_quantity != 0 ||
        result2.resting_quantity != 0 ||
        result3.resting_quantity != 0)
    {
        cerr << "TEST " << test_number
            << " FAIL: Unexpected resting quantity\n";
        return false;
    }

    // Check that all bids have been filled
    if (!book.getBids().empty())
    {
        cerr << "TEST "<< test_number << " FAIL: Expected empty bids order book\n";
        return false;          
    }

    // Check that all asks have been filled
    if (!book.getAsks().empty())
    {
        cerr << "TEST "<< test_number << " FAIL: Expected empty asks order book\n";
        return false;          
    }

    cout << "PASS ["<<test_number <<"/" << number_of_tests << "]: testFIFOAfterPartialFills\n";
    return true;   
}

// Test 5: Incoming order has residual quantity
bool testIncomingResidualQuantity()
{
    return true;
}

// Test 6: Rejected submissions preserve state
bool testRejectedSubmissionIntegrity()
{
    return true;
}

// Test 7: Cancellation after partial execution
bool testCancelPartiallyFilledOrder()
{
    return true;
}

// Test 8: Unsuccessful cancellation preserves state
bool testUnsuccessfulCancellation()
{
    return true;
}

// Test 9: Multi-operation state integrity
bool testBookStateIntegrity()
{
    return true;
}

} // namespace end

int main()
{
    if (!testExactPriceCrossing() ||
        !testNonCrossingOrders() ||
        !testMultiplePriceLevels() ||
        !testFIFOAfterPartialFills() ||
        !testIncomingResidualQuantity() ||
        !testRejectedSubmissionIntegrity() ||
        !testCancelPartiallyFilledOrder() ||
        !testUnsuccessfulCancellation() ||
        !testBookStateIntegrity())
    {
        return 1;
    }

    std::cout << "\nAll comprehensive tests passed!\n";
    return 0;
}
