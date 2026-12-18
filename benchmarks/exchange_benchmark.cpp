#include "exchange/Exchange.hpp"
#include <iostream>

using std::cout;
using std::cerr;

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

    return 0;
}