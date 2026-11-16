# Mini Stock Exchange

A C++20 learning project that simulates a simplified, in-memory stock exchange. The project explores limit orders, order-book design, price–time priority, trade execution, partial fills, automated testing, and the performance trade-offs of different data structures.

> **Status:** Work in progress — **Lesson 6 complete (16 November 2026)**. This is an educational simulation, not a production trading system. It does not connect to a real exchange or handle real money.

## Implemented so far

- **Order modelling:** Buy and sell limit orders with a unique ID, price in integer ticks, and quantity.
- **Validation:** Reject orders with invalid fields and orders whose IDs are already present on either side of the book.
- **Order book:** Separate bid and ask collections, currently stored as `std::vector<Order>`.
- **Price–time priority:** Highest-priced bids and lowest-priced asks take precedence. `std::stable_sort` preserves arrival order among orders at the same price.
- **Top-of-book queries:** Retrieve the best bid/ask price and highest-priority order ID, or `std::nullopt` when that side is empty.
- **Single full-match helper:** `tryExecuteFullMatch()` attempts one equal-quantity match against the best opposing resting order.
- **Order submission:** `submitOrder()` validates an incoming order, executes eligible trades, and places any unfilled remainder in the book.
- **Partial fills:** An incoming order can partially fill a resting order, or be partially filled itself. Remaining quantities are preserved.
- **Multiple executions:** One incoming order can match several resting orders, in price–time priority order, until it is filled or no crossing price remains.
- **Tests:** Separate C++ test programs cover order-book operations, basic matching, and the Lesson 6 submission/partial-fill scenarios.

## How matching works

An incoming **buy** can execute against a resting ask priced **at or below** its limit price. An incoming **sell** can execute against a resting bid priced **at or above** its limit price.

`submitOrder(const Order&)` performs the following steps:

1. **Validate** the incoming order and reject it if its fields are invalid or its ID already exists in the book.
2. **Examine** the highest-priority order on the opposite side.
3. **Check the price:** Stop matching if the best opposing price does not cross the incoming limit.
4. **Execute a trade:** Use the **resting order's price** and the smaller of the two remaining quantities.
5. **Update quantities:** Remove a fully filled resting order or retain its reduced quantity if partially filled.
6. **Repeat** while the incoming order has remaining quantity and eligible resting orders exist.
7. **Rest any remainder:** Insert the unfilled portion of the incoming order on its own side of the book.

Each `Trade` records the **buy order ID**, **sell order ID**, **execution price in ticks**, and **executed quantity**.

### Submission results

`submitOrder()` returns a `SubmissionResult` containing:

| Field | Meaning |
| --- | --- |
| `status` | `Accepted`, `RejectedInvalid`, or `RejectedDuplicate` |
| `trades` | `std::vector<Trade>` containing all executions caused by the submission, in matching order |
| `resting_quantity` | Quantity of the submitted order left resting in the book after matching; zero if fully filled or rejected |

**Accepted does not necessarily mean executed:** A valid order that does not cross the opposite side is accepted and rests in the book with an empty `trades` vector.

### Existing APIs

- **`submitOrder()`** is the submission-and-matching workflow, including partial fills and multiple trades.
- **`addOrder()`** directly inserts a valid order into the book **without matching**. It remains useful for populating the book in tests.
- **`tryExecuteFullMatch()`** remains a narrower helper: it attempts at most one trade and requires the incoming and resting quantities to be equal. It returns `std::nullopt` if no full match can be made.

The equal-quantity restriction applies to `tryExecuteFullMatch()`, **not** to `submitOrder()`.

## Example: partial fills across multiple orders

The following example uses `submitOrder()` to match one incoming buy against multiple resting asks.

```cpp
#include "exchange/OrderBook.hpp"

#include <iostream>

int main()
{
    using namespace exchange;

    OrderBook book;

    // Resting asks, ordered by price (lowest first).
    if (!book.addOrder(Order{1001, Side::Sell, 99, 2}) ||
        !book.addOrder(Order{1002, Side::Sell, 100, 3}) ||
        !book.addOrder(Order{1003, Side::Sell, 102, 5}))
    {
        std::cerr << "Could not add resting orders\n";
        return 1;
    }

    // Buy up to 7 units, paying no more than 101 ticks per unit.
    const Order incoming{2001, Side::Buy, 101, 7};
    const SubmissionResult result = book.submitOrder(incoming);

    if (result.status != SubmissionStatus::Accepted)
    {
        std::cerr << "Order rejected\n";
        return 1;
    }

    for (const Trade& trade : result.trades)
    {
        std::cout << "Executed " << trade.quantity
                  << " units at " << trade.price_ticks
                  << " ticks\n";
    }

    std::cout << "Resting remainder: " << result.resting_quantity
              << " units\n";
}
```

Expected output:

```text
Executed 2 units at 99 ticks
Executed 3 units at 100 ticks
Resting remainder: 2 units
```

The incoming buy does **not** execute against the ask at 102 ticks because that exceeds its 101-tick limit. Its remaining 2 units rest as a bid at 101 ticks. The quantity is conserved: **7 submitted = 2 executed + 3 executed + 2 resting**.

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
    ├── test_matching.cpp
    └── test_partial_fills.cpp
```

- **`exchange_core`** is the reusable library containing the order-book and matching logic.
- **`exchange_cli`** is the application target; a complete interactive trading interface has not yet been implemented.
- **`tests/`** contains standalone programs that test the library independently of the application.

## Build and run

### Requirements

- A compiler supporting C++20
- CMake

From the repository root:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
```

Run the current application target:

```bash
./build/exchange_cli
```

The application is still a starting point for a future command-line simulation, rather than a complete interactive exchange.

### Run tests

Run all CMake-registered tests:

```bash
ctest --test-dir build --output-on-failure
```

The Lesson 6 partial-fill test program is built as **`exchange_partial`** and registered with CTest as **`exchange_partial_fills`**. It can also be run directly:

```bash
./build/exchange_partial
```

Test scenarios include invalid and duplicate submissions, non-crossing orders, full fills on either side, partially filled resting orders, multiple executions, FIFO matching at equal prices, and matching across several price levels.

**Testing note:** Some Lesson 6 scenarios have been checked by inspecting printed order-book and trade details. Those checks should be converted into explicit assertions so that failures are detected automatically. Tests that inspect the first element of an order vector should also verify the expected size before accessing it.

## Current implementation trade-offs

The order book deliberately uses sorted vectors, which keep the matching rules straightforward to inspect while making some updates relatively expensive.

| Operation | Current approach | Approximate complexity |
| --- | --- | --- |
| Retrieve the best bid/ask | Read the first element of a sorted vector | O(1) |
| Check for a duplicate ID | Scan both order vectors | O(n) |
| Insert a resting order | Append and `std::stable_sort` | O(n log n) |
| Update a partially filled best order | Modify its quantity | O(1) |
| Remove a fully filled best order | Erase the first vector element | O(n) |
| Match across multiple resting orders | Repeatedly inspect/update/erase the best order | Up to O(kn), for k fills, excluding final insertion |

Here, `n` is the number of resting orders and `k` is the number of matched resting orders. Sorting may add O(n log n) when an incoming remainder is inserted. These are approximate upper bounds for the current approach, not performance benchmarks.

This simple design is appropriate for learning but is **not optimized for low-latency trading**.

## Current limitations

- Orders and trades exist only in memory; there is no persistent storage or recovery after a restart.
- No networking, live market-data feed, broker connection, or real exchange integration.
- No order cancellation or order modification workflow yet.
- No production exchange features such as comprehensive risk checks, market-session rules, account balances, fees, or concurrency controls.
- The command-line application does not yet expose the full submission workflow interactively.
- Not all test scenarios are enforced by programmatic assertions yet.

## Next steps

- Convert the remaining printed-output checks into automated assertions and harden vector-access checks in tests.
- Implement **order cancellation** and verify book state and priority after cancellation.
- Expand command-line functionality to submit orders and display book/trade activity.
- Consider richer reporting and additional order-book queries.
- Evaluate alternative price-level data structures and benchmark insertion, cancellation, and matching performance.
- Explore persistence, replay, and more advanced exchange mechanics in later stages.

## Purpose

This project is a practical exercise in **modern C++, algorithms, data structures, modular design, and software testing**, using financial market mechanics as a concrete problem domain.

It is intentionally a simplified simulation. It is **not** a production exchange and does not implement the full reliability, security, risk management, concurrency, durability, or connectivity required for real-money trading.
