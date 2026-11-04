#include "exchange/Order.hpp"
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

    std::cout << "Order tests PASSED\n";
    return 0;
}
