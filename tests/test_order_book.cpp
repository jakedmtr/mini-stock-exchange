#include "exchange/Order.hpp"
#include "exchange/OrderBook.hpp"
#include <iostream>

int main()
{
    using namespace exchange;

    const Order buy{
        1001, Side::Buy, 20025, 50
    };

    const Order sell{
        1002, Side::Sell, 20100, 20
    };

    const Order zero_quantity{
        1003, Side::Buy, 20025, 0
    };

    const Order negative_price{
        1004, Side::Sell, -100, 10
    };

    const Order negative_quantity{
        1005, Side::Buy, 20025, -5
    };

    const Order zero_id{
        0, Side::Buy, 20025, 10
    };

    const Order order{
        1001, Side::Buy, 20025, 50
    }; // Expected notional value: 1001250 ticks

    if (!isValid(buy) ||
        !isValid(sell) ||
        isValid(zero_quantity) ||
        isValid(negative_price) ||
        isValid(negative_quantity) ||
        isValid(zero_id) ||
        calculateNotional(order) != 1001250)
    {
        std::cerr << "Order tests FAILED\n";
        return 1;
    }

    OrderBook book;

    // Empty book
    if (book.bestBid().has_value() ||
        book.bestAsk().has_value())
    {
        std::cerr << "Empty book test FAILED\n";
        return 1;
    }

    // Add some orders
    const Order bid1{2001, Side::Buy, 10010, 10};
    const Order bid2{2002, Side::Buy, 10025, 20};

    const Order ask1{2003, Side::Sell, 10050, 10};
    const Order ask2{2004, Side::Sell, 10040, 20};

    if (!book.addOrder(bid1) ||
        !book.addOrder(bid2) ||
        !book.addOrder(ask1) ||
        !book.addOrder(ask2))
    {
        std::cerr << "Order insertion FAILED\n";
        return 1;
    }

    // Verify counts
    if (book.bidCount() != 2 ||
        book.askCount() != 2)
    {
        std::cerr << "Order count test FAILED\n";
        return 1;
    }

    // Verify best prices
    const auto best_bid = book.bestBid();
    const auto best_ask = book.bestAsk();

    if (!best_bid || *best_bid != 10025 ||
        !best_ask || *best_ask != 10040)
    {
        std::cerr << "Best price test FAILED\n";
        return 1;
    }


    // Define original orders
    const Order origBid{2022, Side::Buy, 10040, 20};
    const Order origAsk{2023, Side::Sell, 10240, 50};

    // Insert original orders first
    if (!book.addOrder(origBid) ||
        !book.addOrder(origAsk))
    {
        std::cerr << "Original order insertion FAILED\n";
        return 1;
    }

    // Define duplicate orders with the same IDs
    const Order dupBid{2022, Side::Buy, 10090, 10};
    const Order dupAsk{2023, Side::Sell, 10290, 30};

    // Attempt to insert duplicates
    const bool acceptedBid = book.addOrder(dupBid);
    const bool acceptedAsk = book.addOrder(dupAsk);

    // Verify both duplicates were rejected
    if (acceptedBid || acceptedAsk)
    {
        std::cerr << "Duplicate order test FAILED\n";
        return 1;
    }


    // Test for cross-side duplicate ID orders
    const Order bid5000{5000, Side::Buy, 10040, 20};
    const Order ask5000{5000, Side::Sell, 10100, 20};
    
    // Add buy-side ID so we can check for duplicate ID 
    if (!book.addOrder(bid5000))
    {
        std::cerr << "bid5000 Order insertion FAILED\n";
        return 1;
    }

    // Attempt to add duplicate ID order from sell side
    if (book.addOrder(ask5000))
    {
        std::cerr << "Duplicate cross-side order test FAILED\n";
        return 1;
    }

    // Test for sorting bids and asks by price-time priority
    OrderBook priorityBook;

    const Order newOrder1{11, Side::Buy, 10050, 50};
    const Order newOrder2{12, Side::Buy, 10100, 50};
    const Order newOrder3{13, Side::Buy, 10100, 50};
    const Order newOrder4{14, Side::Buy, 10000, 50};
    const Order newOrder5{21, Side::Sell, 10300, 50};
    const Order newOrder6{22, Side::Sell, 10200, 50};
    const Order newOrder7{23, Side::Sell, 10200, 50};

    if (!priorityBook.addOrder(newOrder1) ||
        !priorityBook.addOrder(newOrder2) ||
        !priorityBook.addOrder(newOrder3) ||
        !priorityBook.addOrder(newOrder4) ||
        !priorityBook.addOrder(newOrder5) ||
        !priorityBook.addOrder(newOrder6) ||
        !priorityBook.addOrder(newOrder7))
    {
        std::cerr << "Order insertion FAILED\n";
        return 1;
    }

    if (priorityBook.bestBid() != 10100)
    {
        std::cerr << "Best bid order test FAILED\n";
        return 1;
    }

    if (priorityBook.bestBidOrderId() != 12)
    {
        std::cerr << "Best bid order ID test FAILED\n";
        return 1;
    }

    if (priorityBook.bestAsk() != 10200)
    {
        std::cerr << "Best ask order test FAILED\n";
        return 1;
    }

    if (priorityBook.bestAskOrderId() != 22)
    {
        std::cerr << "Best ask order ID test FAILED\n";
        return 1;
    }

    // Check that empty books return std::nullopt
    OrderBook emptyBook;

    if (emptyBook.bestBid() != std::nullopt)
    {
        std::cerr << "Empty book bestBid test FAILED\n";
        return 1;
    }

    if (emptyBook.bestAsk() != std::nullopt)
    {
        std::cerr << "Empty book bestAsk test FAILED\n";
        return 1;
    }

    if (emptyBook.bestBidOrderId() != std::nullopt)
    {
        std::cerr << "Empty book bestBidOrderId test FAILED\n";
        return 1;
    }

    if (emptyBook.bestAskOrderId() != std::nullopt)
    {
        std::cerr << "Empty book bestAskOrderId test FAILED\n";
        return 1;
    }

    // Check that a duplicate ID is rejected even if the new order is on the opposite side
    const Order newOrder1dupe{11, Side::Sell, 10150, 50};
    const auto original_ask_count = priorityBook.askCount();
    const bool accepted = priorityBook.addOrder(newOrder1dupe);
    const bool count_changed =
        priorityBook.askCount() != original_ask_count;

    if (accepted || count_changed)
    {
        std::cerr << "Duplicate cross-side order test FAILED\n";
        return 1;
    }

    // Check that a newly inserted order with a better price becomes the highest-priority order
    const Order newOrder8{15, Side::Buy, 11000, 50};

    if (!book.addOrder(newOrder8))
    {
        std::cerr << "newOrder8 Order insertion FAILED\n";
        return 1;
    }

    if (book.bestBid() != 11000)
    {
        std::cerr << "New better priced order become highest priority test FAILED\n";
        return 1;     
    }

    if (book.bestBidOrderId() != 15)
    {
        std::cerr << "New highest-priority order ID test FAILED\n";
        return 1;
    }

    std::cout << "Order tests PASSED\n";
    return 0;
}
