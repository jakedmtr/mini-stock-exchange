# Mini Stock Exchange

A C++20 learning project that models a simplified, in-memory stock exchange. It focuses on order-book design, price–time priority, limit-order matching, automated testing, and the engineering trade-offs involved in building financial systems.

> **Status:** Work in progress — functionality through Lesson 5. This is a teaching project, not a production trading system. It does not connect to a real exchange or handle real money.

## Implemented so far

- **Order modelling:** Buy and sell orders with an ID, price in integer ticks, and quantity.
- **Input validation:** Invalid orders and duplicate order IDs are rejected; IDs must be unique across both sides of the book.
- **Order book:** Separate bid and ask collections backed by `std::vector<Order>`.
- **Price–time priority:** Bids are sorted highest price first, asks lowest price first. `std::stable_sort` preserves arrival order at equal prices.
- **Top-of-book queries:** Retrieve the best bid/ask price and the ID of its highest-priority order, or `std::nullopt` when a side is empty.
- **Basic full-order matching:** Attempt a single execution between an incoming order and the highest-priority resting order on the opposite side.
- **Tests:** Standalone C++ tests for order-book behaviour and matching scenarios, including priority, rejection, and empty-book cases.

## Matching rules and current limitations

An incoming **buy** can match when its limit price is **greater than or equal to** the best resting ask. An incoming **sell** can match when its limit price is **less than or equal to** the best resting bid.

When a full match occurs:

1. The execution price is the **resting order's price**.
2. The trade records the buy order ID, sell order ID, execution price, and quantity.
3. The filled resting order is removed from the book.
4. The incoming order is not added to the book.

**Current restrictions:**

- Matching only succeeds when the incoming and resting quantities are **exactly equal**. Partial fills are not supported yet.
- A matching attempt examines only the best opposing order and can execute **at most one trade**.
- `addOrder()` places an order in the book; it **does not automatically attempt matching**. Call `tryExecuteFullMatch()` explicitly.
- An unsuccessful matching attempt returns `std::nullopt` and leaves the book unchanged. The return value does not distinguish invalid orders, non-crossing prices, and quantity mismatches.
- Orders are stored in memory only. There is no persistence, network connectivity, or live market data.

## Project structure

```text
mini-stock-exchange/
├── CMakeLists.txt
├── README.md
├── .gitignore
├── include/
│   └── exchange/
│       ├── Order.hpp
│       ├── OrderBook.hpp
│       └── Trade.hpp
├── src/
│   └── OrderBook.cpp
├── app/
│   └── main.cpp
└── tests/
    ├── test_order_book.cpp
    └── test_matching.cpp
```

- **`exchange_core`** is the reusable C++ library containing the order-book logic.
- **`exchange_cli`** is the command-line application target; the interactive exchange workflow is not implemented yet.
- **Tests** exercise the library independently of the command-line application.

## Build and run

### Requirements

- A C++ compiler with C++20 support
- CMake

From the repository root:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
```

Run the current command-line application:

```bash
./build/exchange_cli
```

The command-line application is currently a starting point for future functionality, **not** a complete interactive trading interface.

### Run tests

```bash
ctest --test-dir build --output-on-failure
```

You can also run the original order-book test executable directly:

```bash
./build/exchange_tests
```

The matching tests in `tests/test_matching.cpp` must be included as a CMake test target to appear in CTest results. If they have not yet been registered, add that target to `CMakeLists.txt`.

## Example: executing one full match

```cpp
#include "exchange/OrderBook.hpp"
#include "exchange/Trade.hpp"

#include <iostream>

int main()
{
    using namespace exchange;

    OrderBook book;

    // A sell order rests in the book.
    if (!book.addOrder(Order{201, Side::Sell, 10000, 50}))
    {
        std::cerr << "Could not add resting order\n";
        return 1;
    }

    // An incoming buyer is willing to pay up to 10200 ticks.
    const Order incoming{101, Side::Buy, 10200, 50};
    const auto trade = book.tryExecuteFullMatch(incoming);

    if (trade.has_value())
    {
        std::cout << "Executed " << trade->quantity
                  << " units at " << trade->price_ticks
                  << " ticks\n";
    }
}
```

**Expected execution:** 50 units at **10000 ticks**, the resting sell order's price. This example demonstrates the library API; the command-line app does not yet provide this workflow interactively.

## Current implementation trade-offs

The book uses a simple implementation deliberately, so its behaviour is easy to inspect and test before introducing more advanced data structures.

| Operation | Current approach | Approximate complexity |
| --- | --- | --- |
| Retrieve best bid/ask | Read the first element of a sorted vector | O(1) |
| Reject duplicate ID | Scan both order vectors | O(n) |
| Insert order | Append and `std::stable_sort` | O(n log n) |
| Remove a fully filled best order | Erase the first vector element | O(n) |

Here, `n` is the number of resting orders. Insertion complexity is dominated by sorting; the duplicate-ID scan is also linear. These costs are acceptable for the present educational scope but are not intended as a low-latency production design.

## Next steps

- Implement **partial fills**, including remaining quantities.
- Match an incoming order against **multiple resting orders** where possible.
- Integrate matching and resting-order insertion into a single submission workflow.
- Add order cancellation and richer execution results.
- Investigate alternative price-level data structures, profiling, and performance improvements.
- Extend the command-line simulation.

## Purpose

This project is a practical exercise in modern C++, algorithms, data structures, modular design, and testing, with financial exchange mechanics providing a concrete problem domain.

It is intentionally a simplified simulation. It does **not** implement a production exchange's complete risk controls, market rules, concurrency model, durability, or connectivity.
