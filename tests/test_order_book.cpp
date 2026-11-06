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

    // Define some orders
    const Order origBid{2022, Side::Buy, 10040, 20};
    const Order origAsk{2023, Side::Sell, 10240, 50};

    // Now define some orders with same IDs as the above two
    const Order dupBid{2022, Side::Buy, 10090, 10};
    const Order dupAsk{2023, Side::Sell, 10290, 30};
    const bool acceptedBid = book.addOrder(dupBid);
    const bool acceptedAsk = book.addOrder(dupAsk);

    // The original orders that we will check against
    if (!book.addOrder(origBid) ||
    !book.addOrder(origAsk))
    {
        std::cerr << "Original order insertion FAILED\n";
        return 1;
    }

    // Check for duplicate IDs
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

    std::cout << "Order tests PASSED\n";
    return 0;
}
