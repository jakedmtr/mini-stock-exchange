#include "exchange/Order.hpp"
#include "exchange/OrderBook.hpp"
#include "exchange/SubmissionResult.hpp"
#include <iostream>

using std::cout;
using std::cerr;

using namespace exchange;

// Test 1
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
        cout << "PASS [1/12]: testInvalidQuantity\n";
    }

    return passed;
}

// Test 2
bool testInvalidPrice()
{
    OrderBook book;

    const Order incoming{1001, Side::Buy, 0, 100};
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
        cout << "PASS [2/12]: testInvalidPrice\n";
    }

    return passed;
}

// Test 3
bool testDuplicateID()
{
    OrderBook book;

    const Order bid{1001, Side::Buy, 100, 10};
    const Order ask{1001, Side::Sell, 99, 5}; // ask but with duplicate ID
    
    // add the resting order to bids_
    if (!book.addOrder(bid))
    {
        std::cerr << "Order insertion FAILED\n";
        return false;
    }

    const auto result = book.submitOrder(ask); // submit ask with duplicate ID

    bool passed = true;

    if (result.status != SubmissionStatus::RejectedDuplicate)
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

    if (!book.getAsks().empty())
    {
        cerr << "FAIL: Asks order book not empty\n";
        passed = false;
    }

    const auto& bids = book.getBids();

    if (bids.size() != 1)
    {
        cerr << "FAIL: Expected exactly one resting bid\n";
        passed = false;
    }
    else if (bids.front().id != 1001 ||
            bids.front().price_ticks != 100 ||
            bids.front().quantity != 10)
    {
        cerr << "FAIL: Resting bid altered\n";
        passed = false;
    }

    if (passed)
    {
        cout << "PASS [3/12]: testDuplicateID\n";
    }

    return passed;
}

// Test 4
bool testBuyEmptyBook()
{
    OrderBook book;

    const Order bid{1001, Side::Buy, 100, 10};
    const auto result = book.submitOrder(bid);

    bool passed = true;

    if (result.status != SubmissionStatus::Accepted)
    {
        cerr << "FAIL: Order not accepted\n";
        passed = false;
    }

    if (!result.trades.empty())
    {
        cerr << "FAIL: Trades vector not empty\n";
        passed = false;
    }

    if (result.resting_quantity != bid.quantity)
    {
        cerr << "FAIL: Resting quantity not equal to order quantity\n";
        passed = false;
    }

    if (book.getBids().size() != 1)
    {
        cerr << "FAIL: Expected exactly one rested bid\n";
        passed = false;
    }
    else
    {
        const Order& remaining = book.getBids().front();

        if (remaining.id != 1001 ||
            remaining.price_ticks != 100 ||
            remaining.quantity != 10)
        {
            cerr << "FAIL: Incorrect remaining bid\n";
            passed = false;
        }
    }  

    if (!book.getAsks().empty())
    {
        cerr << "FAIL: Expected empty asks book\n";
        passed = false;
    }

    if (passed)
    {
        cout << "PASS [4/12]: testBuyEmptyBook\n";
    }

    return passed;
}

// Test 5
bool testSellEmptyBook()
{
    OrderBook book;

    const Order ask{1001, Side::Sell, 100, 10};
    const auto result = book.submitOrder(ask);

    bool passed = true;

    if (result.status != SubmissionStatus::Accepted)
    {
        cerr << "FAIL: Order not accepted\n";
        passed = false;
    }

    if (!result.trades.empty())
    {
        cerr << "FAIL: Trades vector not empty\n";
        passed = false;
    }

    if (result.resting_quantity != ask.quantity)
    {
        cerr << "FAIL: Resting quantity not equal to order quantity\n";
        passed = false;
    }

    if (book.getAsks().size() != 1)
    {
        cerr << "FAIL: Expected exactly one resting ask\n";
        passed = false;
    }
    else
    {
        const Order& remaining = book.getAsks().front();

        if (remaining.id != 1001 ||
            remaining.price_ticks != 100 ||
            remaining.quantity != 10)
        {
            cerr << "FAIL: Incorrect remaining ask\n";
            passed = false;
        }
    }

    if (!book.getBids().empty())
    {
        cerr << "FAIL: Expected empty bids book\n";
        passed = false;
    }

    if (passed)
    {
        cout << "PASS [5/12]: testSellEmptyBook\n";
    }

    return passed;
}

// Test 6
bool testBuyNoMatch()
{
    OrderBook book;

    const Order ask{1001, Side::Sell, 105, 5};

    // add the resting order to asks_
    if (!book.addOrder(ask))
    {
        std::cerr << "Order insertion FAILED\n";
        return false;
    }

    const Order bid{2001, Side::Buy, 100, 5};
    const auto result = book.submitOrder(bid);

    bool passed = true;

    if (result.status != SubmissionStatus::Accepted)
    {
        cerr << "FAIL: Order not accepted\n";
        passed = false;
    }

    if (!result.trades.empty())
    {
        cerr << "FAIL: Trades vector not empty\n";
        passed = false;
    }

    if (result.resting_quantity != bid.quantity)
    {
        cerr << "FAIL: Resting quantity not equal to order quantity\n";
        passed = false;
    }

    if (book.getAsks().size() != 1)
    {
        cerr << "FAIL: Expected exactly one resting ask\n";
        passed = false;
    }
    else if (book.getAsks()[0].id != 1001 ||
             book.getAsks()[0].price_ticks != 105 ||
             book.getAsks()[0].quantity != 5)
    {
        cerr << "FAIL: Ask information altered\n";
        passed = false;
    }

    if (book.getBids().size() != 1)
    {
        cerr << "FAIL: Expected exactly one rested bid\n";
        passed = false;
    }
    else if (book.getBids()[0].id != 2001 ||
             book.getBids()[0].price_ticks != 100 ||
             book.getBids()[0].quantity != 5)
    {
        cerr << "FAIL: Bid information altered\n";
        passed = false;
    }

    if (passed)
    {
        cout << "PASS [6/12]: testBuyNoMatch\n";
    }

    return passed;
}

// Test 7
bool testSellNoMatch()
{
    OrderBook book;

    const Order bid{1001, Side::Buy, 95, 5};

    // add the resting order to bids_
    if (!book.addOrder(bid))
    {
        std::cerr << "Order insertion FAILED\n";
        return false;
    }

    const Order ask{2001, Side::Sell, 100, 5};
    const auto result = book.submitOrder(ask);

    bool passed = true;

    if (result.status != SubmissionStatus::Accepted)
    {
        cerr << "FAIL: Order not accepted\n";
        passed = false;
    }

    if (!result.trades.empty())
    {
        cerr << "FAIL: Trades vector not empty\n";
        passed = false;
    }

    if (result.resting_quantity != ask.quantity)
    {
        cerr << "FAIL: Resting quantity not equal to order quantity\n";
        passed = false;
    }

    if (book.getBids().size() != 1)
    {
        cerr << "FAIL: Bids order book altered\n";
        passed = false;
    }
    else if (book.getBids()[0].id != 1001 ||
             book.getBids()[0].price_ticks != 95 ||
             book.getBids()[0].quantity != 5)
    {
        cerr << "FAIL: Bid information altered\n";
        passed = false;
    }

    if (book.getAsks().size() != 1)
    {
        cerr << "FAIL: Expected exactly one resting ask\n";
        passed = false;
    }
    else if (book.getAsks()[0].id != 2001 ||
             book.getAsks()[0].price_ticks != 100 ||
             book.getAsks()[0].quantity != 5)
    {
        cerr << "FAIL: Ask information altered\n";
        passed = false;
    }

    if (passed)
    {
        cout << "PASS [7/12]: testSellNoMatch\n";
    }

    return passed;
}

// Test 8
bool testFullBuyMatch()
{
    OrderBook book;

    const Order ask{1001, Side::Sell, 100, 10}; // resting ask
    const Order bid{2001, Side::Buy, 105, 10};
    
    // add the resting order to asks_
    if (!book.addOrder(ask))
    {
        std::cerr << "Order insertion FAILED\n";
        return false;
    }

    const auto result = book.submitOrder(bid);

    bool passed = true;

    if (result.status != SubmissionStatus::Accepted)
    {
        cerr << "FAIL: Order not accepted\n";
        passed = false;
    }

    if (result.trades.size() != 1)
    {
        cerr << "FAIL: Expected exactly one trade\n";
        passed = false;
    }

    if (result.resting_quantity != 0)
    {
        cerr << "FAIL: Resting quantity not zero\n";
        passed = false;
    }

    if (!book.getBids().empty())
    {
        cerr << "FAIL: Bids order book not empty (completed bid not removed)\n";
        passed = false;
    }

    if (!book.getAsks().empty())
    {
        cerr << "FAIL: Asks order book not empty (resting ask not removed)\n";
        passed = false;
    }

    // Verify executed trade details.
    if (result.trades.size() == 1)
    {
        const Trade& trade = result.trades[0];

        if (trade.buy_order_id != 2001 ||
            trade.sell_order_id != 1001 ||
            trade.price_ticks != 100 ||
            trade.quantity != 10)
        {
            cerr << "FAIL: Incorrect trade details\n";
            passed = false;
        }
    }

    if (passed)
    {
        cout << "PASS [8/12]: testFullBuyMatch";
    }

    return passed;
}

// Test 9
bool testFullSellMatch()
{
    OrderBook book;

    const Order bid{1001, Side::Buy, 105, 10}; // resting bid
    const Order ask{2001, Side::Sell, 100, 10};
    
    // add the resting order to bids_
    if (!book.addOrder(bid))
    {
        std::cerr << "Order insertion FAILED\n";
        return false;
    }

    const auto result = book.submitOrder(ask);

    bool passed = true;

    if (result.status != SubmissionStatus::Accepted)
    {
        cerr << "FAIL: Order not accepted\n";
        passed = false;
    }

    if (result.trades.size() != 1)
    {
        cerr << "FAIL: Expected exactly one trade\n";
        passed = false;
    }

    if (result.resting_quantity != 0)
    {
        cerr << "FAIL: Resting quantity not zero\n";
        passed = false;
    }

    if (!book.getBids().empty())
    {
        cerr << "FAIL: Bids order book not empty (resting bid not removed)\n";
        passed = false;
    }

    if (!book.getAsks().empty())
    {
        cerr << "FAIL: Asks order book not empty (completed ask not removed)\n";
        passed = false;
    }

    // Verify executed trade details.
    if (result.trades.size() == 1)
    {
        const Trade& trade = result.trades[0];

        if (trade.buy_order_id != 1001 ||
            trade.sell_order_id != 2001 ||
            trade.price_ticks != 105 ||
            trade.quantity != 10)
        {
            cerr << "FAIL: Incorrect trade details\n";
            passed = false;
        }
    }

    if (passed)
    {
        cout << "PASS [9/12]: testFullSellMatch";
    }

    return passed;
}

// Test 10
bool testPartialRestingFill()
{
    OrderBook book;

    const Order ask{1001, Side::Sell, 100, 10}; // resting ask
    const Order bid{2001, Side::Buy, 105, 4};
    
    // add the resting order to asks_
    if (!book.addOrder(ask))
    {
        std::cerr << "Order insertion FAILED\n";
        return false;
    }

    const auto result = book.submitOrder(bid);

    bool passed = true;

    if (result.status != SubmissionStatus::Accepted)
    {
        cerr << "FAIL: Order not accepted\n";
        passed = false;
    }

    if (result.trades.size() != 1)
    {
        cerr << "FAIL: Expected exactly one trade\n";
        passed = false;
    }

    if (result.resting_quantity != 0)
    {
        cerr << "FAIL: Resting quantity not zero\n";
        passed = false;
    }

    if (!book.getBids().empty())
    {
        cerr << "FAIL: Bids order book not empty (completed bid not removed)\n";
        passed = false;
    }

    // Verify remaining resting ask.
    if (book.getAsks().size() != 1)
    {
        cerr << "FAIL: Expected exactly one remaining ask\n";
        passed = false;
    }
    else
    {
        const Order& remaining = book.getAsks().front();

        if (remaining.id != 1001 ||
            remaining.side != Side::Sell ||
            remaining.price_ticks != 100 ||
            remaining.quantity != 6)
        {
            cerr << "FAIL: Incorrect remaining ask details\n";
            passed = false;
        }
    }

    // Verify executed trade details.
    if (result.trades.size() == 1)
    {
        const Trade& trade = result.trades[0];

        if (trade.buy_order_id != 2001 ||
            trade.sell_order_id != 1001 ||
            trade.price_ticks != 100 ||
            trade.quantity != 4)
        {
            cerr << "FAIL: Incorrect trade details\n";
            passed = false;
        }
    }

    if (passed)
    {
        cout << "PASS [10/12]: testPartialRestingFill";
    }

    return passed;
}

// Test 11
bool testFIFO()
{
    OrderBook book;

    // Insert three resting asks
    const Order ask1{1001, Side::Sell, 100, 2};
    const Order ask2{1002, Side::Sell, 100, 3};
    const Order ask3{1003, Side::Sell, 100, 4};
    
    // Add the resting orders to asks_
    if (!book.addOrder(ask1) ||
        !book.addOrder(ask2) ||
        !book.addOrder(ask3))
    {
        std::cerr << "Order insertions FAILED\n";
        return false;
    }

    // Submit a bid
    const Order bid{2001, Side::Buy, 100, 6};
    const auto result = book.submitOrder(bid);

    bool passed = true;

    if (result.status != SubmissionStatus::Accepted)
    {
        cerr << "FAIL: Order not accepted\n";
        passed = false;
    }

    if (result.trades.empty())
    {
        cerr << "FAIL: Trades vector empty\n";
        passed = false;
    }

    if (result.trades.size() != 3)
    {
        cerr << "FAIL: Expected exactly three trades\n";
        passed = false;
    }

    // Check that order of trades follows FIFO
    if (result.trades.size() == 3)
    {
        if (result.trades[0].sell_order_id != 1001 ||
            result.trades[0].quantity != 2 ||
            result.trades[0].price_ticks != 100)
        {
            cerr << "FAIL: Incorrect first trade\n";
            passed = false;
        }

        if (result.trades[1].sell_order_id != 1002 ||
            result.trades[1].quantity != 3 ||
            result.trades[1].price_ticks != 100)
        {
            cerr << "FAIL: Incorrect second trade\n";
            passed = false;
        }

        if (result.trades[2].sell_order_id != 1003 ||
            result.trades[2].quantity != 1 ||
            result.trades[2].price_ticks != 100)
        {
            cerr << "FAIL: Incorrect third trade\n";
            passed = false;
        }
    }

    // Verify all trades belong to the incoming buyer.
    for (const Trade& trade : result.trades)
    {
        if (trade.buy_order_id != 2001)
        {
            cerr << "FAIL: Incorrect buyer ID in FIFO trade\n";
            passed = false;
        }
    }

    if (result.resting_quantity != 0)
    {
        cerr << "FAIL: Resting quantity not zero\n";
        passed = false;
    }

    if (!book.getBids().empty())
    {
        cerr << "FAIL: Bids order book not empty (completed bid not removed)\n";
        passed = false;
    }

    if (book.getAsks().size() != 1)
    {
        cerr << "FAIL: Expected exactly one remaining ask\n";
        passed = false;
    }
    else
    {
        const Order& remaining = book.getAsks().front();

        if (remaining.id != 1003 ||
            remaining.price_ticks != 100 ||
            remaining.quantity != 3)
        {
            cerr << "FAIL: Incorrect remaining ask\n";
            passed = false;
        }
    }

    if (passed)
    {
        cout << "PASS [11/12]: testFIFO";
    }

    return passed;
}

// Test 12
bool testMultiplePriceLevels()
{
    OrderBook book;

    // Insert three resting asks
    const Order ask1{1001, Side::Sell, 99, 2};
    const Order ask2{1002, Side::Sell, 100, 3};
    const Order ask3{1003, Side::Sell, 102, 5};
    
    // Add the resting orders to asks_
    if (!book.addOrder(ask1) ||
        !book.addOrder(ask2) ||
        !book.addOrder(ask3))
    {
        std::cerr << "Order insertions FAILED\n";
        return false;
    }

    // Submit a bid
    const Order bid{2001, Side::Buy, 101, 7};
    const auto result = book.submitOrder(bid);

    bool passed = true;

    if (result.status != SubmissionStatus::Accepted)
    {
        cerr << "FAIL: Order not accepted\n";
        passed = false;
    }

    if (result.trades.empty())
    {
        cerr << "FAIL: Trades vector empty\n";
        passed = false;
    }

    if (result.trades.size() != 2)
    {
        cerr << "FAIL: Expected exactly two trades\n";
        passed = false;
    }

    // Check that each trade is correct
    if (result.trades.size() == 2)
    {
        if (result.trades[0].sell_order_id != 1001 ||
            result.trades[0].quantity != 2 ||
            result.trades[0].price_ticks != 99)
        {
            cerr << "FAIL: Incorrect first trade\n";
            passed = false;
        }

        if (result.trades[1].sell_order_id != 1002 ||
            result.trades[1].quantity != 3 ||
            result.trades[1].price_ticks != 100)
        {
            cerr << "FAIL: Incorrect second trade\n";
            passed = false;
        }
    }

    // Verify buyer IDs.
    for (const Trade& trade : result.trades)
    {
        if (trade.buy_order_id != 2001)
        {
            cerr << "FAIL: Incorrect buyer ID\n";
            passed = false;
        }
    }

    if (result.resting_quantity != 2)
    {
        cerr << "FAIL: Expected a resting quantity of 2\n";
        passed = false;
    }

    // Verify remaining bid
    if (book.getBids().size() == 1)
    {
        const Order& remaining = book.getBids().front();

        if (remaining.id != 2001 ||
            remaining.side != Side::Buy ||
            remaining.price_ticks != 101 ||
            remaining.quantity != 2)
        {
            cerr << "FAIL: Incorrect remaining bid details\n";
            passed = false;
        }
    }

    // Verify remaining ask
    if (book.getAsks().size() == 1)
    {
        const Order& remaining = book.getAsks().front();

        if (remaining.id != 1003 ||
            remaining.side != Side::Sell ||
            remaining.price_ticks != 102 ||
            remaining.quantity != 5)
        {
            cerr << "FAIL: Incorrect remaining ask details\n";
            passed = false;
        }
    }

    if (passed)
    {
        cout << "PASS [12/12]: testMultiplePriceLevels";
    }

    return passed;
}

int main()
{
    // Test 1: Reject incoming orders with quantity 0.
    {
        if (!testInvalidQuantity())
        {
            cerr << "Partial fill tests FAILED (testInvalidQuantity)\n";
            return 1;
        }
    }

    // Test 2: Reject incoming orders with price 0.
    {
        if (!testInvalidPrice())
        {
            cerr << "Partial fill tests FAILED (testInvalidPrice)\n";
            return 1;
        }
    }

    // Test 3: Reject an order with a duplicate ID.
    {
        if (!testDuplicateID())
        {
            cerr << "Partial fill tests FAILED (testDuplicateID)\n";
            return 1;
        }
    } 

    // Test 4: An empty book cannot execute a trade (BUY).
    {
        if (!testBuyEmptyBook())
        {
            cerr << "Partial fill tests FAILED (testBuyEmptyBook)\n";
            return 1;
        }
    } 

    // Test 5: An empty book cannot execute a trade (SELL).
    {
        if (!testSellEmptyBook())
        {
            cerr << "Partial fill tests FAILED (testSellEmptyBook)\n";
            return 1;
        }
    } 

    // Test 6: BUY accepted but no trade as price is below best ask.
    {
        if (!testBuyNoMatch())
        {
            cerr << "Partial fill tests FAILED (testBuyNoMatch)\n";
            return 1;
        }
    } 

    // Test 7: SELL accepted but no trade as price is above best bid.
    {
        if (!testSellNoMatch())
        {
            cerr << "Partial fill tests FAILED (testSellNoMatch)\n";
            return 1;
        }
    } 

    // Test 8: BUY fully matches one ask. Both orders should be removed.
    {
        if (!testFullBuyMatch())
        {
            cerr << "Partial fill tests FAILED (testFullBuyMatch)\n";
            return 1;
        }
    } 

    // Test 9: SELL fully matches one bid. Both orders should be removed.
    {
        if (!testFullSellMatch())
        {
            cerr << "Partial fill tests FAILED (testFullSellMatch)\n";
            return 1;
        }
    } 

    // Test 10: New order is smaller than resting order so resting order's quantity is reduced.
    {
        if (!testPartialRestingFill())
        {
            cerr << "Partial fill tests FAILED (testPartialRestingFill)\n";
            return 1;
        }
    } 

    // Test 11: Multiple resting orders at the same price; expect correct FIFO execution order. 
    {
        if (!testFIFO())
        {
            cerr << "Partial fill tests FAILED (testFIFO)\n";
            return 1;
        }
    } 

    // Test 12: Incoming order crosses multiple price levels; expect multiple trades. 
    {
        if (!testMultiplePriceLevels())
        {
            cerr << "Partial fill tests FAILED (testMultiplePriceLevels)\n";
            return 1;
        }
    } 

    cout << "\nAll partial fill tests passed!\n";

    return 0;
}
