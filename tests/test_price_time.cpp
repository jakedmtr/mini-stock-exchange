#include "exchange/Order.hpp"
#include "exchange/OrderBook.hpp"
#include <iostream>

using std::cout;
using std::cerr;

using namespace exchange;

constexpr int number_of_tests = 6;

// Test 1
bool testBidsCorrectPTOrder()
    // After insertion we expect the internal bid vector (in order of IDs) to be:
    // 102 -> 104 -> 103 -> 101 -> 105
{
    OrderBook book;

    const Order order1{101, Side::Buy, 100, 10};
    const Order order2{102, Side::Buy, 102, 20};
    const Order order3{103, Side::Buy, 101, 15};
    const Order order4{104, Side::Buy, 102, 5};
    const Order order5{105, Side::Buy, 100, 8};
    
    bool passed = true;

    if (
        !book.addOrder(order1) ||
        !book.addOrder(order2) ||
        !book.addOrder(order3) ||
        !book.addOrder(order4) ||
        !book.addOrder(order5))
    {
        cerr << "TEST 1 FAIL: Order insertion failed\n";
        return false;
    }

    const auto& bids = book.getBids();

    if (bids.size() != 5)
    {
        cerr << "TEST 1 FAIL: Incorrect number of bids\n";
        return false;
    }

    if (
        bids[0].id != 102 ||
        bids[1].id != 104 ||
        bids[2].id != 103 ||
        bids[3].id != 101 ||
        bids[4].id != 105)
    {
        cerr << "TEST 1 FAIL: Bids not in correct price-time order\n";
        passed = false; 
    }

    if (passed)
    {
        cout << "PASS [1/" << number_of_tests <<"]: testBidsCorrectPTOrder\n";
    }

    return passed;
}

// Test 2
bool testAsksCorrectPTOrder()
    // After insertion we expect the internal ask vector (in order of IDs) to be:
    // 101 -> 105 -> 103 -> 102 -> 104
{
    OrderBook book;

    const Order order1{101, Side::Sell, 100, 10};
    const Order order2{102, Side::Sell, 102, 20};
    const Order order3{103, Side::Sell, 101, 15};
    const Order order4{104, Side::Sell, 102, 5};
    const Order order5{105, Side::Sell, 100, 8};
    
    bool passed = true;

    if (
        !book.addOrder(order1) ||
        !book.addOrder(order2) ||
        !book.addOrder(order3) ||
        !book.addOrder(order4) ||
        !book.addOrder(order5))
    {
        cerr << "TEST 2 FAIL: Order insertion failed\n";
        return false;
    }
    
    const auto& asks = book.getAsks();

    if (asks.size() != 5)
    {
        cerr << "TEST 2 FAIL: Incorrect number of asks\n";
        return false;
    }

    if (
        asks[0].id != 101 ||
        asks[1].id != 105 ||
        asks[2].id != 103 ||
        asks[3].id != 102 ||
        asks[4].id != 104)
    {
        cerr << "TEST 2 FAIL: Asks not in correct price-time order\n";
        passed = false; 
    }

    if (passed)
    {
        cout << "PASS [2/" << number_of_tests <<"]: testAsksCorrectPTOrder\n";
    }

    return passed;
}

// Test 3
bool testIncomingBuyRespectsAsksFIFO()
{
    OrderBook book;

    // Add three asks to the order book
    const Order order1{201, Side::Sell, 100, 10};
    const Order order2{202, Side::Sell, 100, 20};
    const Order order3{203, Side::Sell, 100, 30};

    bool passed = true;

    if (
        !book.addOrder(order1) ||
        !book.addOrder(order2) ||
        !book.addOrder(order3))
    {
        cerr << "TEST 3 FAIL: Order insertion failed\n";
        return false;
    }

    // Submit an incoming bid
    const Order incoming{204, Side::Buy, 100, 45};
    const SubmissionResult result = book.submitOrder(incoming);
    
    if (result.status != SubmissionStatus::Accepted)
    {
        cerr << "TEST 3 FAIL: Incoming order not accepted\n";
        passed = false;
    }

    if (result.trades.size() != 3)
    {
        cerr << "TEST 3 FAIL: Expected exactly three trades\n";
        passed = false;
    }
    else if ( // Check that the trades appear in the expected order
        result.trades[0].buy_order_id != 204 ||
        result.trades[0].sell_order_id != 201 ||
        result.trades[0].price_ticks != 100 ||
        result.trades[0].quantity != 10 ||
        result.trades[1].buy_order_id != 204 ||
        result.trades[1].sell_order_id != 202 ||
        result.trades[1].price_ticks != 100 ||
        result.trades[1].quantity != 20 ||
        result.trades[2].buy_order_id != 204 ||
        result.trades[2].sell_order_id != 203 ||
        result.trades[2].price_ticks != 100 ||
        result.trades[2].quantity != 15)
    {
        cerr << "TEST 3 FAIL: Trades executed in incorrect order and/or trade details incorrect\n";
        passed = false;
    }
    
    if (result.resting_quantity != 0)
    {
        cerr << "TEST 3 FAIL: Incorrect resting quantity\n";
        passed = false;
    }

    if (book.getAsks().size() != 1)
    {
        cerr << "TEST 3 FAIL: Expected exactly one resting ask\n";
        return false;
    }

    const auto& remaining = book.getAsks()[0];

    if (remaining.id != 203 ||
        remaining.price_ticks != 100 ||
        remaining.quantity != 15)
    {
        cerr << "TEST 3 FAIL: Incorrect remaining ask\n";
        passed = false;
    }

    if (passed)
    {
        cout << "PASS [3/" << number_of_tests <<"]: testIncomingBuyRespectsAsksFIFO\n";
    }

    return passed;
}

// Test 4
bool testIncomingSellRespectsBidFIFO()
{
    OrderBook book;

    // Add three asks to the order book
    const Order order1{201, Side::Buy, 100, 10};
    const Order order2{202, Side::Buy, 100, 20};
    const Order order3{203, Side::Buy, 100, 30};

    bool passed = true;

    if (
        !book.addOrder(order1) ||
        !book.addOrder(order2) ||
        !book.addOrder(order3))
    {
        cerr << "TEST 4 FAIL: Order insertion failed\n";
        return false;
    }

    // Submit an incoming ask
    const Order incoming{204, Side::Sell, 100, 45};
    const SubmissionResult result = book.submitOrder(incoming);
    
    if (result.status != SubmissionStatus::Accepted)
    {
        cerr << "TEST 4 FAIL: Incoming order not accepted\n";
        passed = false;
    }

    if (result.trades.size() != 3)
    {
        cerr << "TEST 4 FAIL: Expected exactly three trades\n";
        passed = false;
    }
    else if ( // Check that the trades appear in the expected order
        result.trades[0].buy_order_id != 201 ||
        result.trades[0].sell_order_id != 204 ||
        result.trades[0].price_ticks != 100 ||
        result.trades[0].quantity != 10 ||
        result.trades[1].buy_order_id != 202 ||
        result.trades[1].sell_order_id != 204 ||
        result.trades[1].price_ticks != 100 ||
        result.trades[1].quantity != 20 ||
        result.trades[2].buy_order_id != 203 ||
        result.trades[2].sell_order_id != 204 ||
        result.trades[2].price_ticks != 100 ||
        result.trades[2].quantity != 15)
    {
        cerr << "TEST 4 FAIL: Trades executed in incorrect order and/or trade details incorrect\n";
        passed = false;
    }
    
    if (result.resting_quantity != 0)
    {
        cerr << "TEST 4 FAIL: Incorrect resting quantity\n";
        passed = false;
    }

    if (book.getBids().size() != 1)
    {
        cerr << "TEST 4 FAIL: Expected exactly one resting bid\n";
        return false;
    }

    const auto& remaining = book.getBids()[0];

    if (remaining.id != 203 ||
        remaining.price_ticks != 100 ||
        remaining.quantity != 15)
    {
        cerr << "TEST 4 FAIL: Incorrect remaining bid\n";
        passed = false;
    }

    if (passed)
    {
        cout << "PASS [4/" << number_of_tests <<"]: testIncomingSellRespectsBidFIFO\n";
    }

    return passed;
}

// Test 5
bool testBuyMultipleLevelPricePriority()
{
    OrderBook book;

    // Add four asks to the order book
    const Order order1{301, Side::Sell, 103, 10};
    const Order order2{302, Side::Sell, 100, 8};
    const Order order3{303, Side::Sell, 101, 12};
    const Order order4{304, Side::Sell, 100, 10};

    bool passed = true;

    if (
        !book.addOrder(order1) ||
        !book.addOrder(order2) ||
        !book.addOrder(order3) ||
        !book.addOrder(order4))
    {
        cerr << "TEST 5 FAIL: Order insertion failed\n";
        return false;
    }

    // Submit incoming bid order
    const Order incoming{305, Side::Buy, 101, 25};
    const SubmissionResult result = book.submitOrder(incoming);

    // Expect: ID:302 -> 8 shares @ 100, ID:304 -> 10 shares @ 100, ID:303 -> 7 shares @ 101
    // Expect: ID:301 to remain rested

    if (result.status != SubmissionStatus::Accepted)
    {
        cerr << "TEST 5 FAIL: Order not accepted\n";
        passed = false;
    }

    if (result.resting_quantity != 0)
    {
        cerr << "TEST 5 FAIL: Expected zero resting quantity\n";
        passed = false;
    }

    if (result.trades.size() != 3)
    {
        cerr << "TEST 5 FAIL: Expected exactly three trades\n";
        passed = false;
    }
    else if (
        result.trades[0].buy_order_id != 305 ||
        result.trades[0].sell_order_id != 302 ||
        result.trades[0].quantity != 8 ||
        result.trades[0].price_ticks != 100 ||
        result.trades[1].buy_order_id != 305 ||
        result.trades[1].sell_order_id != 304 ||
        result.trades[1].quantity != 10 ||
        result.trades[1].price_ticks != 100 ||
        result.trades[2].buy_order_id != 305 ||
        result.trades[2].sell_order_id != 303 ||
        result.trades[2].quantity != 7 ||
        result.trades[2].price_ticks != 101)
    {
        cerr << "TEST 5 FAIL: Execution order and/or details of trades incorrect\n";
        passed = false;
    }

    if (book.getAsks().size() != 2)
    {
        cerr << "TEST 5 FAIL: Expected exactly two resting asks in order book\n";
        return false;
    }
    else if (
        book.getAsks()[0].id != 303 ||
        book.getAsks()[1].id != 301)
    {
        cerr << "TEST 5 FAIL: Resting asks not ordered by price-time priority\n";
        passed = false;
    }

    if (book.getAsks()[0].quantity != 5 || book.getAsks()[0].price_ticks != 101)
    {
        cerr << "TEST 5 FAIL: Expected exactly five shares remaining for resting ask with ID 303 @ 101 ticks\n";
        passed = false;
    }

    if (book.getAsks()[1].quantity != 10 || book.getAsks()[1].price_ticks != 103)
    {
        cerr << "TEST 5 FAIL: Expected exactly ten shares remaining for resting ask with ID 301 @ 103 ticks\n";
        passed = false;
    }
    
    if (passed)
    {
        cout << "PASS [5/" << number_of_tests <<"]: testBuyMultipleLevelPricePriority\n";
    }

    return passed;
}

// Test 6
bool testSellMultipleLevelPricePriority()
{
    OrderBook book;

    // Add four bids to the order book
    const Order order1{301, Side::Buy, 103, 10};
    const Order order2{302, Side::Buy, 98, 8};
    const Order order3{303, Side::Buy, 101, 12};
    const Order order4{304, Side::Buy, 102, 10};

    bool passed = true;

    if (
        !book.addOrder(order1) ||
        !book.addOrder(order2) ||
        !book.addOrder(order3) ||
        !book.addOrder(order4))
    {
        cerr << "TEST 6 FAIL: Order insertion failed\n";
        return false;
    }

    // Submit incoming ask order
    const Order incoming{305, Side::Sell, 101, 25};
    const SubmissionResult result = book.submitOrder(incoming);

    // Expect: ID:301 -> 10 shares @ 103, ID:304 -> 10 shares @ 102, ID:303 -> 5 shares @ 101
    // Expect: ID:303 to have 7 shares remaining
    // Expect: ID:302 to remain rested

    if (result.status != SubmissionStatus::Accepted)
    {
        cerr << "TEST 6 FAIL: Order not accepted";
        passed = false;
    }

    if (result.resting_quantity != 0)
    {
        cerr << "TEST 6 FAIL: Expected zero resting quantity\n";
        passed = false;
    }

    if (result.trades.size() != 3)
    {
        cerr << "TEST 6 FAIL: Expected exactly three trades\n";
        passed = false;
    }
    else if (
        result.trades[0].buy_order_id != 301 ||
        result.trades[0].sell_order_id != 305 ||
        result.trades[0].quantity != 10 ||
        result.trades[0].price_ticks != 103 ||
        result.trades[1].buy_order_id != 304 ||
        result.trades[1].sell_order_id != 305 ||
        result.trades[1].quantity != 10 ||
        result.trades[1].price_ticks != 102 ||
        result.trades[2].buy_order_id != 303 ||
        result.trades[2].sell_order_id != 305 ||
        result.trades[2].quantity != 5 ||
        result.trades[2].price_ticks != 101)
    {
        cerr << "TEST 6 FAIL: Execution order and/or details of trades incorrect\n";
        passed = false;
    }

    if (book.getBids().size() != 2)
    {
        cerr << "TEST 6 FAIL: Expected exactly two resting bids in order book\n";
        return false;
    }
    else if (
        book.getBids()[0].id != 303 ||
        book.getBids()[1].id != 302)
    {
        cerr << "TEST 6 FAIL: Resting bids not ordered by price-time priority\n";
        passed = false;
    }

    if (book.getBids()[0].quantity != 7 || book.getBids()[0].price_ticks != 101)
    {
        cerr << "TEST 6 FAIL: Expected exactly seven shares remaining for resting bid with ID 303 @ 101 ticks\n";
        passed = false;
    }

    if (book.getBids()[1].quantity != 8 || book.getBids()[1].price_ticks != 98)
    {
        cerr << "TEST 6 FAIL: Expected exactly eight shares remaining for resting bid with ID 302 @ 98 ticks\n";
        passed = false;
    }
    
    if (passed)
    {
        cout << "PASS [6/" << number_of_tests <<"]: testSellMultipleLevelPricePriority\n";
    }

    return passed;
}

int main()
{
    // Test 1
    {
        if (!testBidsCorrectPTOrder())
        {
            cerr << "Price-time tests failed (testBidsCorrectPTOrder()\n)";
            return 1;
        }
    }

    // Test 2
    {
        if (!testAsksCorrectPTOrder())
        {
            cerr << "Price-time tests failed (testAsksCorrectPTOrder()\n)";
            return 1;
        }
    }

    // Test 3
    {
        if (!testIncomingBuyRespectsAsksFIFO())
        {
            cerr << "Price-time tests failed (testIncomingBuyRespectsAsksFIFO()\n)";
            return 1;
        }
    }

    // Test 4
    {
        if (!testIncomingSellRespectsBidFIFO())
        {
            cerr << "Price-time tests failed (testIncomingSellRespectsBidFIFO()\n)";
            return 1;
        }
    }
    
    // Test 5
    {
        if (!testBuyMultipleLevelPricePriority())
        {
            cerr << "Price-time tests failed (testBuyMultipleLevelPricePriority()\n)";
            return 1;
        }
    }

    // Test 6
    {
        if (!testSellMultipleLevelPricePriority())
        {
            cerr << "Price-time tests failed (testSellMultipleLevelPricePriority()\n)";
            return 1;
        }
    }

    cout << "\nAll price-time tests passed!\n";

    return 0;
}


// continue from task 4.1