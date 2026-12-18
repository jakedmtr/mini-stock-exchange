#include "exchange/Exchange.hpp"

#include <iostream>
#include <random>
#include <vector>
#include <cstddef>

using std::cout;
using std::cerr;

namespace exchange
{

struct BenchmarkOrder {
    Side side;
    PriceTicks price;
    Quantity quantity;
};

std::vector<BenchmarkOrder> generateOrders(
    std::size_t count,
    unsigned int seed
)
{
    std::vector<BenchmarkOrder> orders;
    orders.reserve(count);

    std::mt19937 generator{seed};

    std::bernoulli_distribution side{0.50};
    std::uniform_int_distribution<PriceTicks> price{9'900, 11'000};
    std::uniform_int_distribution<Quantity> quantity{1, 100};

    for (std::size_t i = 0; i < count; ++i)
    {
        orders.push_back({
            side(generator) ? Side::Buy : Side::Sell,
            price(generator),
            quantity(generator)
        });
    }

    return orders;
}

} // namespace exchange

int main()
{
    cout << "Mini Stock Exchange Benchmark\n";

    exchange::Exchange market;

    if (!market.addStock("AAPL"))
    {
        cerr << "Error: Couldn't register stock AAPL\n";
        return 1;
    }

    cout << "Stock AAPL registered successfully\n";

    const auto orders = exchange::generateOrders(10, 42);

    cout << "\nGenerated orders: " << orders.size() << '\n';
    cout << "\nSIDE\tPRICE\tQUANTITY\n";
    for (const auto& order : orders)
    {
        cout << (order.side == exchange::Side::Buy ? "Buy" : "Sell")
             << '\t' << order.price
             << '\t' << order.quantity
             << '\n';
    }

    return 0;
}
