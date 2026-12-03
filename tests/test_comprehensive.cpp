#include "exchange/Order.hpp"
#include "exchange/OrderBook.hpp"

#include <iostream>

namespace
{
using namespace exchange;
using std::cerr;
using std::cout;

constexpr int number_of_tests = 10;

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

    cout << "PASS ["<<test_number << "/" << number_of_tests << "]: testExactPriceCrossing\n";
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

    if (book.bidCount() != 1)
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

    if (book.askCount() != 1)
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

    cout << "PASS ["<<test_number << "/" << number_of_tests << "]: testNonCrossingOrders\n";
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

    if (book.askCount() != 1)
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

    cout << "PASS ["<<test_number << "/" << number_of_tests << "]: testMultiplePriceLevels\n";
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

    if (book.askCount() != 1)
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
        cerr << "TEST " << test_number << " FAIL: Unexpected resting quantity\n";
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

    cout << "PASS ["<<test_number << "/" << number_of_tests << "]: testFIFOAfterPartialFills\n";
    return true;   
}

// Test 5: Incoming order has residual quantity
bool testIncomingResidualQuantity()
    // Expect: Buy order 52 accepted, one trade with sell order 51
    // Trade price 100, quantity 5
    // Incoming buy order has resting quantity 4 at price 101
    // One resting bid (order 52), no resting asks
    // Best bid = 101
{
    constexpr int test_number = 5;
    OrderBook book;

    // Insert new sell order
    const Order order{51, Side::Sell, 100, 5};

    if (!book.addOrder(order))
    {
        cerr << "TEST "<< test_number << " FAIL: Order insertion failure\n";
        return false;    
    }

    // Submit a buy order
    const SubmissionResult result = book.submitOrder({52, Side::Buy, 101, 9});

    if (result.status != SubmissionStatus::Accepted)
    {
        cerr << "TEST "<< test_number << " FAIL: Buy order 52 not accepted\n";
        return false;           
    }

    if (result.trades.size() != 1)
    {
        cerr << "TEST "<< test_number << " FAIL: Expected exactly one trade for buy order 52\n";
        return false;    
    }

    const Trade& trade = result.trades[0];

    if (trade.buy_order_id != 52 ||
        trade.sell_order_id != 51 ||
        trade.price_ticks != 100 ||
        trade.quantity != 5)
    {
        cerr << "TEST "<< test_number << " FAIL: Incorrect trade details for buy order 52\n";
        return false;   
    }

    // Buy order should be partially filled
    if (result.resting_quantity != 4)
    {
        cerr << "TEST " << test_number << " FAIL: Unexpected resting quantity\n";
        return false;
    }
    
    if (book.bidCount() != 1)
    {
        cerr << "TEST "<< test_number << " FAIL: Expected exactly one resting bid in order book\n";
        return false;          
    }

    const Order bid = book.getBids().front();

    if (bid.id != 52 ||
        bid.price_ticks != 101 ||
        bid.quantity != 4)
    {
        cerr << "TEST "<< test_number << " FAIL: Incorrect details for bid 52\n";
        return false;      
    }

    // Check that all asks have been filled
    if (!book.getAsks().empty())
    {
        cerr << "TEST "<< test_number << " FAIL: Expected empty asks order book\n";
        return false;          
    }

    cout << "PASS ["<<test_number << "/" << number_of_tests << "]: testIncomingResidualQuantity\n";
    return true; 
}

// Test 6: Rejected submissions preserve state
bool testRejectedSubmissionIntegrity()
    // Expect: Order 62 rejected (invalid quantity)
    // Order 61 rejected (duplicate active ID)
    // Both rejected submissions generate zero trades and zero resting quantity
    // Original buy order 61 remains unchanged (price 100, quantity 10)
    // No sell orders inserted after rejected submissions
    // Sell order 63 accepted and fully matches buy order 61 for 10 shares
    // Both sides of order book empty after successful match
{
    constexpr int test_number = 6;
    OrderBook book;

    // Insert initial buy order
    const Order order{61, Side::Buy, 100, 10};

    if (!book.addOrder(order))
    {
        cerr << "TEST " << test_number << " FAIL: Order insertion failure\n";
        return false;
    }

    // Submit an invalid buy order (zero quantity)
    const SubmissionResult result1 = book.submitOrder({62, Side::Buy, 100, 0});

    if (result1.status != SubmissionStatus::RejectedInvalid)
    {
        cerr << "TEST " << test_number << " FAIL: Expected order 62 to be rejected as invalid\n";
        return false;
    }

    if (!result1.trades.empty() || result1.resting_quantity != 0)
    {
        cerr << "TEST " << test_number << " FAIL: Invalid order generated trades or resting quantity\n";
        return false;
    }

    // Submit a sell order with a duplicate active ID
    const SubmissionResult result2 = book.submitOrder({61, Side::Sell, 99, 5});

    if (result2.status != SubmissionStatus::RejectedDuplicate)
    {
        cerr << "TEST " << test_number << " FAIL: Expected duplicate order 61 to be rejected\n";
        return false;
    }

    if (!result2.trades.empty() || result2.resting_quantity != 0)
    {
        cerr << "TEST " << test_number << " FAIL: Duplicate order generated trades or resting quantity\n";
        return false;
    }

    // Verify the original buy order remains unchanged
    if (book.bidCount() != 1)
    {
        cerr << "TEST " << test_number << " FAIL: Expected exactly one resting bid\n";
        return false;
    }

    const Order bid = book.getBids().front();

    if (bid.id != 61 ||
        bid.price_ticks != 100 ||
        bid.quantity != 10)
    {
        cerr << "TEST " << test_number << " FAIL: Original buy order 61 was modified\n";
        return false;
    }

    // Verify no sell orders were inserted
    if (!book.getAsks().empty())
    {
        cerr << "TEST " << test_number << " FAIL: Expected empty asks order book\n";
        return false;
    }

    // Submit a valid sell order to match the original buy order
    const SubmissionResult result3 = book.submitOrder({63, Side::Sell, 100, 10});

    if (result3.status != SubmissionStatus::Accepted)
    {
        cerr << "TEST " << test_number << " FAIL: Sell order 63 not accepted\n";
        return false;
    }

    if (result3.trades.size() != 1)
    {
        cerr << "TEST " << test_number << " FAIL: Expected exactly one trade for sell order 63\n";
        return false;
    }

    const Trade& trade = result3.trades[0];

    if (trade.buy_order_id != 61 ||
        trade.sell_order_id != 63 ||
        trade.price_ticks != 100 ||
        trade.quantity != 10)
    {
        cerr << "TEST " << test_number << " FAIL: Incorrect trade details for sell order 63\n";
        return false;
    }

    if (result3.resting_quantity != 0)
    {
        cerr << "TEST " << test_number << " FAIL: Expected zero resting quantity\n";
        return false;
    }

    // Verify both sides of the order book are empty
    if (!book.getBids().empty())
    {
        cerr << "TEST " << test_number << " FAIL: Expected empty bids order book\n";
        return false;
    }

    if (!book.getAsks().empty())
    {
        cerr << "TEST " << test_number << " FAIL: Expected empty asks order book\n";
        return false;
    }

    cout << "PASS [" << test_number << "/" << number_of_tests
         << "]: testRejectedSubmissionIntegrity\n";

    return true;
}

// Test 7: Cancellation after partial execution
bool testCancelPartiallyFilledOrder()
    // Expect: Buy order 73 accepted, matches sell order 71 for 4 shares
    // Sell order 71 has 6 shares remaining before cancellation
    // Cancelling order 71 succeeds
    // Buy order 74 accepted, matches sell order 72 for 7 shares
    // No further trades against cancelled order 71
    // Both sides of order book empty after final match
{
    constexpr int test_number = 7;
    OrderBook book;

    // Insert two sell orders at the same price
    const Order order1{71, Side::Sell, 100, 10};
    const Order order2{72, Side::Sell, 100, 7};

    if (!book.addOrder(order1) ||
        !book.addOrder(order2))
    {
        cerr << "TEST " << test_number << " FAIL: Order insertion failure\n";
        return false;
    }

    // Submit a buy order to partially fill order 71
    const SubmissionResult result1 = book.submitOrder({73, Side::Buy, 100, 4});

    if (result1.status != SubmissionStatus::Accepted)
    {
        cerr << "TEST " << test_number << " FAIL: Buy order 73 not accepted\n";
        return false;
    }

    if (result1.trades.size() != 1)
    {
        cerr << "TEST " << test_number << " FAIL: Expected exactly one trade for buy order 73\n";
        return false;
    }

    const Trade& trade1 = result1.trades[0];

    if (trade1.buy_order_id != 73 ||
        trade1.sell_order_id != 71 ||
        trade1.price_ticks != 100 ||
        trade1.quantity != 4)
    {
        cerr << "TEST " << test_number << " FAIL: Incorrect trade details for buy order 73\n";
        return false;
    }

    if (result1.resting_quantity != 0)
    {
        cerr << "TEST " << test_number << " FAIL: Expected zero resting quantity for buy order 73\n";
        return false;
    }

    // Verify that order 71 is partially filled
    if (book.getAsks().size() != 2)
    {
        cerr << "TEST " << test_number << " FAIL: Expected exactly two resting asks\n";
        return false;
    }

    const Order ask1 = book.getAsks().front();

    if (ask1.id != 71 ||
        ask1.price_ticks != 100 ||
        ask1.quantity != 6)
    {
        cerr << "TEST " << test_number << " FAIL: Incorrect remaining quantity for order 71\n";
        return false;
    }

    // Cancel the partially filled order
    if (!book.cancelOrder(71))
    {
        cerr << "TEST " << test_number << " FAIL: Cancellation of order 71 failed\n";
        return false;
    }

    // Verify that only order 72 remains
    if (book.askCount() != 1)
    {
        cerr << "TEST " << test_number << " FAIL: Expected exactly one resting ask after cancellation\n";
        return false;
    }

    const Order ask2 = book.getAsks().front();

    if (ask2.id != 72 ||
        ask2.price_ticks != 100 ||
        ask2.quantity != 7)
    {
        cerr << "TEST " << test_number << " FAIL: Incorrect details for remaining ask 72\n";
        return false;
    }

    // Submit another buy order
    const SubmissionResult result2 = book.submitOrder({74, Side::Buy, 100, 7});

    if (result2.status != SubmissionStatus::Accepted)
    {
        cerr << "TEST " << test_number << " FAIL: Buy order 74 not accepted\n";
        return false;
    }

    if (result2.trades.size() != 1)
    {
        cerr << "TEST " << test_number << " FAIL: Expected exactly one trade for buy order 74\n";
        return false;
    }

    const Trade& trade2 = result2.trades[0];

    if (trade2.buy_order_id != 74 ||
        trade2.sell_order_id != 72 ||
        trade2.price_ticks != 100 ||
        trade2.quantity != 7)
    {
        cerr << "TEST " << test_number << " FAIL: Incorrect trade details for buy order 74\n";
        return false;
    }

    if (result2.resting_quantity != 0)
    {
        cerr << "TEST " << test_number << " FAIL: Expected zero resting quantity for buy order 74\n";
        return false;
    }

    // Verify both sides of the order book are empty
    if (!book.getBids().empty() || !book.getAsks().empty())
    {
        cerr << "TEST " << test_number << " FAIL: Expected empty order book\n";
        return false;
    }

    cout << "PASS [" << test_number << "/" << number_of_tests
         << "]: testCancelPartiallyFilledOrder\n";

    return true;
}

// Test 8: Unsuccessful cancellation preserves state
bool testUnsuccessfulCancellation()
    // Expect: Cancelling nonexistent order 999 returns false
    // Cancelling existing order 81 returns true
    // Cancelling order 81 again returns false
    // Buy order 82 remains unchanged (price 90, quantity 3)
    // No resting asks remain
    // Exactly one resting bid remains (order 82)
{
    constexpr int test_number = 8;
    OrderBook book;

    // Insert a sell order and a non-crossing buy order
    const Order order1{81, Side::Sell, 100, 5};
    const Order order2{82, Side::Buy, 90, 3};

    if (!book.addOrder(order1) ||
        !book.addOrder(order2))
    {
        cerr << "TEST " << test_number << " FAIL: Order insertion failure\n";
        return false;
    }

    // Attempt to cancel a nonexistent order
    if (book.cancelOrder(999))
    {
        cerr << "TEST " << test_number << " FAIL: Expected cancellation of order 999 to fail\n";
        return false;
    }

    // Verify that the unsuccessful cancellation did not modify the book
    if (book.bidCount() != 1 ||
        book.askCount() != 1)
    {
        cerr << "TEST " << test_number << " FAIL: Order book modified after unsuccessful cancellation\n";
        return false;
    }

    const Order bid1 = book.getBids().front();
    const Order ask1 = book.getAsks().front();

    if (bid1.id != 82 ||
        bid1.price_ticks != 90 ||
        bid1.quantity != 3 ||
        ask1.id != 81 ||
        ask1.price_ticks != 100 ||
        ask1.quantity != 5)
    {
        cerr << "TEST " << test_number << " FAIL: Order details changed after unsuccessful cancellation\n";
        return false;
    }

    // Cancel existing sell order 81
    if (!book.cancelOrder(81))
    {
        cerr << "TEST " << test_number << " FAIL: Expected cancellation of order 81 to succeed\n";
        return false;
    }

    // Verify that order 81 was removed
    if (!book.getAsks().empty())
    {
        cerr << "TEST " << test_number << " FAIL: Expected empty asks order book\n";
        return false;
    }

    // Attempt to cancel order 81 again
    if (book.cancelOrder(81))
    {
        cerr << "TEST " << test_number << " FAIL: Expected second cancellation of order 81 to fail\n";
        return false;
    }

    // Verify that the remaining buy order is unchanged
    if (book.bidCount() != 1)
    {
        cerr << "TEST " << test_number << " FAIL: Expected exactly one resting bid\n";
        return false;
    }

    const Order bid2 = book.getBids().front();

    if (bid2.id != 82 ||
        bid2.price_ticks != 90 ||
        bid2.quantity != 3)
    {
        cerr << "TEST " << test_number << " FAIL: Incorrect details for remaining bid 82\n";
        return false;
    }

    // Verify no sell orders remain
    if (!book.getAsks().empty())
    {
        cerr << "TEST " << test_number << " FAIL: Unexpected resting ask after cancellation\n";
        return false;
    }

    cout << "PASS [" << test_number << "/" << number_of_tests
         << "]: testUnsuccessfulCancellation\n";

    return true;
}

// Test 9: Multi-operation state integrity
bool testBookStateIntegrity()
    // Expect: Buy order 93 accepted, matches sell order 92 for 7 shares
    // First trade price 101, quantity 7
    // Buy order 93 rests with remaining quantity 3 at price 101
    // Sell order 94 accepted, matches buy order 93 for 3 shares
    // Second trade price 101, quantity 3
    // Sell order 94 rests with remaining quantity 2 at price 100
    // Buy order 91 remains unchanged (price 99, quantity 8)
    // Final book contains one bid (order 91) and one ask (order 94)
    // Best bid = 99, best ask = 100
{
    constexpr int test_number = 9;
    OrderBook book;

    // Insert initial buy and sell orders
    const Order order1{91, Side::Buy, 99, 8};
    const Order order2{92, Side::Sell, 101, 7};

    if (!book.addOrder(order1) ||
        !book.addOrder(order2))
    {
        cerr << "TEST " << test_number << " FAIL: Order insertion failure\n";
        return false;
    }

    // Submit buy order 93 to match sell order 92
    const SubmissionResult result1 = book.submitOrder({93, Side::Buy, 101, 10});

    if (result1.status != SubmissionStatus::Accepted)
    {
        cerr << "TEST " << test_number << " FAIL: Buy order 93 not accepted\n";
        return false;
    }

    if (result1.trades.size() != 1)
    {
        cerr << "TEST " << test_number << " FAIL: Expected exactly one trade for buy order 93\n";
        return false;
    }

    const Trade& trade1 = result1.trades[0];

    if (trade1.buy_order_id != 93 ||
        trade1.sell_order_id != 92 ||
        trade1.price_ticks != 101 ||
        trade1.quantity != 7)
    {
        cerr << "TEST " << test_number << " FAIL: Incorrect trade details for buy order 93\n";
        return false;
    }

    if (result1.resting_quantity != 3)
    {
        cerr << "TEST " << test_number << " FAIL: Expected resting quantity of 3 for buy order 93\n";
        return false;
    }

    // Verify that order 93 rests in the book
    if (book.bidCount() != 2)
    {
        cerr << "TEST " << test_number << " FAIL: Expected exactly two resting bids\n";
        return false;
    }

    if (!book.getAsks().empty())
    {
        cerr << "TEST " << test_number << " FAIL: Expected empty asks order book after first match\n";
        return false;
    }

    const Order bid1 = book.getBids().front();

    if (bid1.id != 93 ||
        bid1.price_ticks != 101 ||
        bid1.quantity != 3)
    {
        cerr << "TEST " << test_number << " FAIL: Incorrect details for resting bid 93\n";
        return false;
    }

    // Submit sell order 94 to match the remaining quantity of order 93
    const SubmissionResult result2 = book.submitOrder({94, Side::Sell, 100, 5});

    if (result2.status != SubmissionStatus::Accepted)
    {
        cerr << "TEST " << test_number << " FAIL: Sell order 94 not accepted\n";
        return false;
    }

    if (result2.trades.size() != 1)
    {
        cerr << "TEST " << test_number << " FAIL: Expected exactly one trade for sell order 94\n";
        return false;
    }

    const Trade& trade2 = result2.trades[0];

    if (trade2.buy_order_id != 93 ||
        trade2.sell_order_id != 94 ||
        trade2.price_ticks != 101 ||
        trade2.quantity != 3)
    {
        cerr << "TEST " << test_number << " FAIL: Incorrect trade details for sell order 94\n";
        return false;
    }

    if (result2.resting_quantity != 2)
    {
        cerr << "TEST " << test_number << " FAIL: Expected resting quantity of 2 for sell order 94\n";
        return false;
    }

    // Verify exactly one resting bid and one resting ask remain
    if (book.bidCount() != 1 ||
        book.askCount() != 1)
    {
        cerr << "TEST " << test_number << " FAIL: Expected one bid and one ask in final book\n";
        return false;
    }

    const Order bid2 = book.getBids().front();
    const Order ask = book.getAsks().front();

    // Verify that original buy order 91 remains unchanged
    if (bid2.id != 91 ||
        bid2.price_ticks != 99 ||
        bid2.quantity != 8)
    {
        cerr << "TEST " << test_number << " FAIL: Original buy order 91 was modified\n";
        return false;
    }

    // Verify that sell order 94 rests with the correct remaining quantity
    if (ask.id != 94 ||
        ask.price_ticks != 100 ||
        ask.quantity != 2)
    {
        cerr << "TEST " << test_number << " FAIL: Incorrect details for resting ask 94\n";
        return false;
    }

    cout << "PASS [" << test_number << "/" << number_of_tests
         << "]: testBookStateIntegrity\n";

    return true;
}

// Test 10: Find an order
bool testFindOrder()
    // Expect: Orders 91 and 92 get found
    // Order 93 (nonexistent) doesn't get found
{
    constexpr int test_number = 10;
    OrderBook book;

    // Insert initial buy and sell orders
    const Order order1{91, Side::Buy, 99, 8};
    const Order order2{92, Side::Sell, 101, 7};
    const Order order3{95, Side::Sell, 105, 7};

    if (!book.addOrder(order1) ||
        !book.addOrder(order2) ||
        !book.addOrder(order3))
    {
        cerr << "TEST " << test_number << " FAIL: Order insertion failure\n";
        return false;
    }

    const auto found1 = book.findOrder(order1.id);

    if (!found1.has_value())
    {
        cerr << "TEST " << test_number << " FAIL: Buy order not found\n";
        return false;
    }

    const auto found2 = book.findOrder(order2.id);

    if (!found2.has_value())
    {
        cerr << "TEST " << test_number << " FAIL: Sell order not found\n";
        return false;
    }

    const auto nonexistent1 = book.findOrder(93);

    if (nonexistent1.has_value())
    {
        cerr << "TEST " << test_number << " FAIL: Expected std::nullopt\n";
        return false;
    }

    // Define empty book
    OrderBook emptyBook;

    const auto nonexistent2 = book.findOrder(94);

    if (nonexistent2.has_value())
    {
        cerr << "TEST " << test_number << " FAIL: Empty book; expected std::nullopt\n";
        return false;
    }

    // Cancel order and then try to find by id
    const auto cancelled = book.cancelOrder(95);
    const auto found3 = book.findOrder(order3.id);

    if (cancelled && found3.has_value())
    {
        cerr << "TEST " << test_number << " FAIL: Expected std::nullopt for cancelled order\n";
        return false;
    }

    // Setup new order to test for fully executed orders
    OrderBook newBook;
    const Order order4{96, Side::Sell, 100, 6};
    
    if (!newBook.addOrder(order4))
    {
        cerr << "TEST " << test_number << " FAIL: Order 4 insertion failure\n";
        return false;
    }

    const SubmissionResult result1 = newBook.submitOrder({76, Side::Buy, 100, 6});

    if (result1.status != SubmissionStatus::Accepted)
    {
        cerr << "TEST " << test_number << " FAIL: Buy order 76 not accepted\n";
        return false;
    }

    if (result1.trades.size() != 1)
    {
        cerr << "TEST " << test_number << " FAIL: Expected exactly one trade for buy order 76\n";
        return false;
    }

    const Trade& trade1 = result1.trades[0];

    if (trade1.buy_order_id != 76 ||
        trade1.sell_order_id != 96 ||
        trade1.price_ticks != 100 ||
        trade1.quantity != 6)
    {
        cerr << "TEST " << test_number << " FAIL: Incorrect trade details for buy order 76\n";
        return false;
    }

    if (result1.resting_quantity != 0)
    {
        cerr << "TEST " << test_number << " FAIL: Expected resting quantity of 0 for buy order 76\n";
        return false;
    }

    // Verify that bids book is empty after trade
    if (!newBook.getBids().empty())
    {
        cerr << "TEST " << test_number << " FAIL: Expected empty bids order book\n";
        return false;
    }

    // Verify that asks book is empty after trade
    if (!newBook.getAsks().empty())
    {
        cerr << "TEST " << test_number << " FAIL: Expected empty asks order book\n";
        return false;
    }

    // Now that we have verified that the order has been fully executed and removed
    // we can try to search for it. Expect to return std::nullopt
    const auto nonexistent3 = book.findOrder(96);

    if (nonexistent3.has_value())
    {
        cerr << "TEST " << test_number << " FAIL: Expected std::nullopt\n";
        return false;
    }

    cout << "PASS [" << test_number << "/" << number_of_tests
         << "]: testFindOrder\n";

    return true;
}

} // namespace end

int main()
{
    int passed = 0;

    passed += testExactPriceCrossing();
    passed += testNonCrossingOrders();
    passed += testMultiplePriceLevels();
    passed += testFIFOAfterPartialFills();
    passed += testIncomingResidualQuantity();
    passed += testRejectedSubmissionIntegrity();
    passed += testCancelPartiallyFilledOrder();
    passed += testUnsuccessfulCancellation();
    passed += testBookStateIntegrity();
    passed += testFindOrder();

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
