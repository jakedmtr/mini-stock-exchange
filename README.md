# Mini Stock Exchange

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

Mini Stock Exchange is an in-memory stock exchange simulator written in C++20. It maintains an independent order book for each stock, matches orders by price and time, and records every trade.

Use the interactive command-line interface (CLI) to submit orders and inspect the books, or run the benchmark suite to measure throughput, latency and scaling across five workloads.

[Getting started](#getting-started) · [CLI commands](#available-commands) · [Example session](#example-trading-session) · [Architecture](#architecture) · [Testing](#testing) · [Benchmarks](#benchmarks)

> **Status — Work in progress**
>
> This is an educational simulation. It does not connect to a real exchange or handle real money.

## Features

### Interactive command-line interface

- Register stock symbols dynamically.
- Submit buy and sell limit orders.
- Cancel resting orders.
- Display formatted order books.
- Display the best bid, best ask and bid–ask spread.
- View exchange-wide or stock-specific trade history.
- Display total trade counts and executed trading volume.
- Validate user input and report errors without terminating the application.
- Execute scripted trading sessions through standard input.

### Exchange management

- Support for multiple independently registered stocks.
- Separate order books for each stock symbol.
- Stock-specific order submission and cancellation.
- Exchange-wide trade history.
- Trade history filtering by stock symbol.
- Stock-specific trading volume calculations.
- Case-sensitive stock symbol lookup.

### Matching engine

- Buy and sell limit orders.
- Integer-based price representation.
- Price–time priority.
- FIFO execution at equal prices.
- Full and partial fills.
- Multiple executions from a single incoming order.
- Execution at the resting order's price.
- Automatic insertion of unfilled quantities.
- Duplicate active order ID detection.
- Order cancellation by ID.
- Internal order-book consistency checks in assertion-enabled builds.

### Automated testing

- Standalone C++ test executables.
- CMake and CTest integration.
- Comprehensive regression testing.
- Multi-stock exchange testing.
- CLI startup testing.
- Scripted integration scenarios with expected output.
- Invalid input and error-handling scenarios.

### Performance benchmarking

- Replay five synthetic workloads against the same exchange library as the CLI.
- Measure orders per second and individual submission latency, including P50, P95 and P99.
- Compare execution times across five input sizes and export results to CSV.

## Getting started

### Requirements

- A compiler supporting C++20
- CMake 3.20 or later
- A compatible build system, such as Make or Ninja

### Build

Run the following commands from the repository root.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
```

### Run

```bash
./build/exchange_cli
```

The application starts with an empty exchange and displays the following prompt.

```text
Mini Stock Exchange
Type 'help' for available commands.

exchange>
```

Enter `help` to display the available commands or `quit` to exit.

## Command-line interface

The application processes one command per line. Commands and stock symbols are case-sensitive.

### Available commands

| Command | Description |
| --- | --- |
| `add <ticker>` | Register a stock with an empty order book. |
| `buy <ticker> <id> <price> <quantity>` | Submit a buy limit order. |
| `sell <ticker> <id> <price> <quantity>` | Submit a sell limit order. |
| `cancel <ticker> <id>` | Cancel a resting order. |
| `book <ticker>` | Display a stock's order book and spread. |
| `trades` | Display the exchange-wide trade history. |
| `trades <ticker>` | Display the trade history for a specific stock. |
| `help` | Display available commands. |
| `quit` | Exit the application. |

### Command arguments

| Argument | Description | Example |
| --- | --- | --- |
| `<ticker>` | Case-sensitive stock symbol | `AAPL` |
| `<id>` | Positive integer order ID | `1001` |
| `<price>` | Positive integer price in ticks | `15000` |
| `<quantity>` | Positive integer number of shares | `100` |

Order IDs must be unique among currently resting orders within the same stock's order book, across both bids and asks.

Different stocks may use the same order ID. An ID can also be reused after its original order has been fully executed or cancelled.

### Price representation

Prices are represented using integer ticks, where one tick equals $0.01.

| Price in ticks | Monetary equivalent |
| ---: | ---: |
| `1` | $0.01 |
| `100` | $1.00 |
| `15000` | $150.00 |
| `25050` | $250.50 |

Using integer ticks avoids floating-point rounding errors when comparing prices and determining whether orders can execute.

The CLI expects prices in ticks. Enter `15000` for a price of $150.00.

## Example trading session

The following session demonstrates stock registration, FIFO matching, partial fills, order cancellation and trade history.

### 1. Register a stock

```text
exchange> add AAPL
Stock AAPL added successfully.
```

Each registered stock receives its own independent order book.

### 2. Submit limit orders

```text
exchange> buy AAPL 1 15000 100
Order 1 accepted.

Trades executed: 0
Resting quantity: 100

exchange> buy AAPL 2 15000 50
Order 2 accepted.

Trades executed: 0
Resting quantity: 50

exchange> sell AAPL 3 15200 100
Order 3 accepted.

Trades executed: 0
Resting quantity: 100
```

Both buy orders rest at 15,000 ticks. The sell order rests at 15,200 ticks because its minimum acceptable price exceeds the highest available bid.

### 3. Submit an order that crosses the spread

```text
exchange> sell AAPL 4 14900 120
Order 4 accepted.
Trade: BUY ID #1 | SELL ID #4 | Price: 15000 | Quantity: 100
Trade: BUY ID #2 | SELL ID #4 | Price: 15000 | Quantity: 20

Trades executed: 2
Resting quantity: 0
```

The incoming sell order matches both resting buy orders.

- Order `1` executes first because it arrived before order `2` at the same price.
- Order `1` is completely filled.
- Order `2` is partially filled, leaving 30 shares resting.
- Order `4` is completely filled through two separate executions.
- Both trades execute at the resting bid price of 15,000 ticks.

The incoming sell order was willing to accept 14,900 ticks but received the better available price of 15,000 ticks.

### 4. Inspect the order book

```text
exchange> book AAPL

Order Book: AAPL

BIDS
            Order ID |                Price |             Quantity
                   2 |                15000 |                   30

ASKS
            Order ID |                Price |             Quantity
                   3 |                15200 |                  100

Best bid: 15000
Best ask: 15200
Spread: 200
```

The order book displays all resting orders in matching priority order.

The bid–ask spread is calculated as follows.

```text
Spread = Best ask - Best bid
       = 15200 - 15000
       = 200 ticks
```

This represents a spread of $2.00.

An empty side of the book displays `(empty)`. An unavailable best price displays `N/A`. The spread is also displayed as `N/A` whenever either side is empty.

### 5. Cancel a partially filled order

```text
exchange> cancel AAPL 2
Order 2 cancelled successfully.
```

Cancellation removes the remaining 30 shares belonging to order `2`. Previously executed trades remain in the trade history.

### 6. Inspect trade history

```text
exchange> trades AAPL

Trade History - AAPL
              Ticker |               Buy ID |              Sell ID |                Price |             Quantity
                AAPL |                    1 |                    4 |                15000 |                  100
                AAPL |                    2 |                    4 |                15000 |                   20

Total trades: 2
Total volume: 120
```

Trading volume is the sum of executed quantities. Each execution contributes its quantity once.

### 7. Exit the application

```text
exchange> quit
```

All registered stocks, resting orders and trade history are discarded when the application exits.

## Multiple stock support

The `Exchange` class manages an independent order book for each registered stock.

For example, the following commands create three stocks and submit orders to two of them.

```text
add AAPL
add MSFT
add NVDA

buy AAPL 1 15000 100
sell AAPL 2 15000 50

buy MSFT 3 25000 100
sell MSFT 4 24900 100

book AAPL
book MSFT
book NVDA

trades AAPL
trades MSFT
trades NVDA
trades

quit
```

Orders submitted for one stock can only match orders belonging to that stock.

| Command | Result |
| --- | --- |
| `book AAPL` | Displays Apple's resting orders. |
| `book MSFT` | Displays Microsoft's resting orders. |
| `book NVDA` | Displays an empty order book. |
| `trades AAPL` | Displays AAPL executions. |
| `trades MSFT` | Displays MSFT executions. |
| `trades NVDA` | Reports that no trades have been recorded. |
| `trades` | Displays executions across all registered stocks. |

The exchange-wide trade history preserves the order in which executions occurred.

## Input validation and error handling

The CLI validates command arguments before passing requests to the exchange.

Numeric arguments are parsed using `std::from_chars`, allowing the application to detect malformed input, incomplete conversions and values outside the supported integer range.

### Numeric requirements

| Field | C++ type | Supported CLI range |
| --- | --- | --- |
| Order ID | `std::uint64_t` | 1 to 18,446,744,073,709,551,615 |
| Price | `std::int64_t` | 1 to 9,223,372,036,854,775,807 |
| Quantity | `std::int64_t` | 1 to 9,223,372,036,854,775,807 |

The CLI rejects the following inputs.

- Missing required arguments.
- Unexpected additional arguments.
- Negative or zero numeric values.
- Decimal prices and quantities.
- Numeric values containing trailing characters.
- Numeric values outside the supported range.
- Unknown commands.
- Duplicate stock registrations.
- Orders referencing unregistered stocks.
- Duplicate active order IDs within the same book.
- Cancellation requests for nonexistent resting orders.

### Example errors

```text
exchange> buy AAPL 1 15000 0
Error: Missing or invalid arguments.

exchange> buy AAPL 1 15000 100abc
Error: Missing or invalid arguments.

exchange> buy AAPL 1 15000 100 extra
Error: Too many arguments.

exchange> sell UNKNOWN 2 15000 100
Stock UNKNOWN does not exist.

exchange> cancel AAPL 999
Error: Order 999 does not exist.

exchange> help extra
Error: 'help' takes no arguments.

exchange> quit now
Error: 'quit' takes no arguments.

exchange> hello
Error: Command 'hello' not recognised. Type 'help' for available commands.
```

These examples assume that `AAPL` has already been registered.

Invalid commands produce an error message and allow the user to continue the session.

Empty input lines are ignored. Reaching the end of standard input also terminates the application normally.

### Trading volume overflow protection

The CLI checks whether adding another executed quantity would exceed the maximum value representable by `exchange::Quantity`.

If the total exceeds the supported range, individual trades and the trade count are still displayed.

```text
Total volume: exceeds supported range
```

This prevents signed integer overflow while calculating the displayed trading volume.

## How matching works

The matching engine implements **price–time priority**.

### Price priority

- Buy orders are prioritised from highest to lowest price.
- Sell orders are prioritised from lowest to highest price.

### Time priority

Orders at the same price are matched in their original arrival order, following FIFO (First In, First Out) priority.

The current implementation uses `std::stable_sort` to preserve the relative order of equally priced orders.

### Matching conditions

An incoming buy order can execute when the best resting ask satisfies the following condition.

```text
Best ask <= Incoming buy limit
```

An incoming sell order can execute when the best resting bid satisfies the following condition.

```text
Best bid >= Incoming sell limit
```

### Order submission workflow

`OrderBook::submitOrder()` performs the following operations.

1. Validate the incoming order.
2. Reject duplicate active order IDs.
3. Examine the highest-priority opposing order.
4. Determine whether the prices are compatible.
5. Execute a trade at the resting order's price.
6. Reduce the remaining quantities of both orders.
7. Remove any fully executed resting order.
8. Continue matching while eligible orders and incoming quantity remain.
9. Insert any unfilled incoming quantity into the appropriate side of the book.

The executed quantity for each trade is calculated using the smaller remaining quantity.

```cpp
const Quantity executed_quantity = std::min(
    incoming_remaining_quantity,
    resting_order.quantity
);
```

### Partial fills across multiple price levels

Consider the following resting sell orders.

| Order ID | Price in ticks | Quantity |
| ---: | ---: | ---: |
| 1001 | 99 | 2 |
| 1002 | 100 | 3 |
| 1003 | 102 | 5 |

An incoming buy order arrives with a limit of 101 ticks and a quantity of 7 shares.

```text
buy AAPL 2001 101 7
```

The matching engine produces the following executions.

| Buy ID | Sell ID | Execution price | Quantity |
| ---: | ---: | ---: | ---: |
| 2001 | 1001 | 99 | 2 |
| 2001 | 1002 | 100 | 3 |

Order `1003` remains untouched because its asking price exceeds the incoming buy limit.

The remaining two shares of order `2001` rest as a bid at 101 ticks.

Quantity is conserved throughout the submission.

```text
Submitted quantity = Executed quantity + Resting quantity

7 = 2 + 3 + 2
```

## Order cancellation

A resting order can be cancelled using its stock symbol and order ID.

```text
cancel AAPL 1001
```

Cancellation removes the entire remaining quantity of the specified order.

| Order state | Cancellation behaviour |
| --- | --- |
| Unfilled resting order | Removes the entire order. |
| Partially filled resting order | Removes its remaining quantity. |
| Fully executed order | Reports that the order does not exist. |
| Previously cancelled order | Reports that the order does not exist. |
| Unknown order ID | Reports that the order does not exist. |
| Unregistered stock | Reports that the stock does not exist. |

Previously executed trades remain valid and recorded.

Cancelling an order preserves the relative priority of all surviving orders.

## Architecture

The CLI and the benchmark are separate executables linked against `exchange_core`. Both use the same order routing, matching and trade recording code.

```mermaid
flowchart TD
    CLI["exchange_cli"] --> Exchange["Exchange"]
    Benchmark["exchange_benchmark"] --> Exchange
    Exchange --> History["Trade history"]
    Exchange --> AAPL["OrderBook AAPL"]
    Exchange --> MSFT["OrderBook MSFT"]
    Exchange --> NVDA["OrderBook NVDA"]
```

### Command-line interface

**`app/main.cpp`**

Responsible for user interaction and presentation.

- Reading complete input lines using `std::getline`.
- Tokenising commands using `std::istringstream`.
- Parsing numeric arguments using `std::from_chars`.
- Detecting missing and unexpected arguments.
- Dispatching commands to dedicated handler functions.
- Formatting order books and trade history using `std::setw`.
- Displaying submission results and error messages.
- Checking displayed trading volume for overflow.

The CLI delegates stock management and matching decisions to the core exchange library.

### Benchmark executable

**[`benchmarks/exchange_benchmark.cpp`](benchmarks/exchange_benchmark.cpp)**

Generates and validates order sequences, times submissions, calculates latency statistics and exports scaling results. The [benchmark guide](#benchmarks) covers build options, measurement boundaries and CSV fields.

### Exchange

**`include/exchange/Exchange.hpp`**  
**`src/Exchange.cpp`**

Responsible for managing multiple stocks and maintaining exchange-wide trade history.

Order books are stored in the following container.

```cpp
std::unordered_map<std::string, OrderBook> books_;
```

Executed trades are stored separately.

```cpp
std::vector<TradeRecord> trade_history_;
```

The exchange provides the following public operations.

| Method | Responsibility |
| --- | --- |
| `addStock()` | Register a new stock symbol. |
| `hasStock()` | Check whether a stock is registered. |
| `stockCount()` | Return the number of registered stocks. |
| `submitOrder()` | Route an order to its stock's book and record executions. |
| `cancelOrder()` | Cancel a resting order for a specific stock. |
| `findOrderBook()` | Retrieve read-only access to a stock's order book. |
| `tradeHistory()` | Retrieve the exchange-wide trade history. |
| `tradeHistory(symbol)` | Retrieve a copy of a stock's trade history. |
| `tradedVolume(symbol)` | Calculate a stock's total executed quantity. |

### OrderBook

**`include/exchange/OrderBook.hpp`**  
**`src/OrderBook.cpp`**

Responsible for maintaining and matching orders belonging to a single stock.

Resting orders are stored in two sorted vectors.

```cpp
std::vector<Order> bids_;
std::vector<Order> asks_;
```

| Method | Responsibility |
| --- | --- |
| `submitOrder()` | Validate, match and rest incoming orders. |
| `addOrder()` | Insert a valid order directly without matching. |
| `cancelOrder()` | Remove a resting order by ID. |
| `findOrder()` | Retrieve a copy of a resting order. |
| `bestBid()` | Retrieve the highest bid price. |
| `bestAsk()` | Retrieve the lowest ask price. |
| `bestBidOrderId()` | Retrieve the highest-priority bid ID. |
| `bestAskOrderId()` | Retrieve the highest-priority ask ID. |
| `bidCount()` | Retrieve the number of resting bids. |
| `askCount()` | Retrieve the number of resting asks. |
| `getBids()` | Provide read-only access to resting bids. |
| `getAsks()` | Provide read-only access to resting asks. |
| `tryExecuteFullMatch()` | Attempt one equal-quantity match against the best opposing order. |

The normal submission workflow uses `submitOrder()`, which supports partial fills and multiple executions.

### Internal consistency checks

The order book contains a private `checkInvariants()` function used by assertions to detect inconsistent internal state during development.

The checks verify that:

- Bids are sorted from highest to lowest price.
- Asks are sorted from lowest to highest price.
- All resting orders satisfy the validation rules.
- Each order belongs to the correct side of the book.
- All resting order IDs are unique within the book.

These checks are active when assertions are enabled.

## Core data types

### Order

Defined in `include/exchange/Order.hpp`.

```cpp
using OrderId = std::uint64_t;
using PriceTicks = std::int64_t;
using Quantity = std::int64_t;

enum class Side
{
    Buy,
    Sell
};

struct Order
{
    OrderId id;
    Side side;
    PriceTicks price_ticks;
    Quantity quantity;
};
```

An order represents a request to buy or sell a specified quantity at a limit price.

### Trade

Defined in `include/exchange/Trade.hpp`.

```cpp
struct Trade
{
    OrderId buy_order_id;
    OrderId sell_order_id;
    PriceTicks price_ticks;
    Quantity quantity;
};
```

Each trade represents a single execution between two orders.

### TradeRecord

Defined in `include/exchange/TradeRecord.hpp`.

```cpp
struct TradeRecord
{
    std::string symbol;
    Trade trade;
};
```

A `TradeRecord` associates an execution with its stock symbol, allowing trades from multiple order books to be stored in a shared history.

### SubmissionResult

Defined in `include/exchange/SubmissionResult.hpp`.

```cpp
enum class SubmissionStatus
{
    Accepted,
    RejectedInvalid,
    RejectedDuplicate
};

struct SubmissionResult
{
    SubmissionStatus status;
    std::vector<Trade> trades;
    Quantity resting_quantity;
};
```

| Field | Meaning |
| --- | --- |
| `status` | Whether the order was accepted or rejected. |
| `trades` | All executions generated by the submission, in matching order. |
| `resting_quantity` | Unfilled quantity remaining in the book after submission. |

An accepted order may produce zero, one or multiple executions.

`Exchange::submitOrder()` returns a `std::optional<SubmissionResult>`. An empty optional indicates that the requested stock has not been registered.

### CancelStatus

Defined in `include/exchange/Exchange.hpp`.

```cpp
enum class CancelStatus
{
    Cancelled,
    StockNotFound,
    OrderNotFound
};
```

The cancellation result distinguishes between successful cancellation, an unknown stock and an unknown resting order.

## Project structure

```text
MiniSE/
├── CMakeLists.txt
├── README.md
├── .gitignore
├── app/
│   └── main.cpp
├── benchmarks/
│   └── exchange_benchmark.cpp
├── include/
│   └── exchange/
│       ├── Exchange.hpp
│       ├── Order.hpp
│       ├── OrderBook.hpp
│       ├── SubmissionResult.hpp
│       ├── Trade.hpp
│       └── TradeRecord.hpp
├── src/
│   ├── Exchange.cpp
│   ├── Order.cpp
│   └── OrderBook.cpp
└── tests/
    ├── run_scenario.cmake
    ├── test_comprehensive.cpp
    ├── test_exchange.cpp
    ├── test_matching.cpp
    ├── test_order_book.cpp
    ├── test_partial_fills.cpp
    ├── test_price_time.cpp
    └── scenarios/
        ├── full_session.txt
        ├── full_session_output.txt
        ├── invalid_inputs.txt
        ├── invalid_inputs_output.txt
        ├── startup.txt
        └── startup_output.txt
```

## Build targets

CMake builds a static library, the CLI and a benchmark executable. Enabling `BUILD_TESTING` also builds six standalone C++ test executables.

| Target | Purpose |
| --- | --- |
| `exchange_core` | Core exchange and matching-engine static library. |
| `exchange_cli` | Interactive command-line application. |
| `exchange_benchmark` | Workload validation, throughput, latency and scaling reports. |
| `exchange_tests` | Order-book and cancellation tests. |
| `exchange_trades` | Trade-matching tests. |
| `exchange_partial` | Partial-fill tests. |
| `exchange_pt` | Price–time priority tests. |
| `comprehensive_tests` | Comprehensive regression tests. |
| `exchange_multi_book` | Multi-stock exchange tests. |

## Testing

### Run all registered tests

```bash
ctest --test-dir build --output-on-failure
```

CTest currently registers seven tests.

| CTest name | Executable |
| --- | --- |
| `exchange_smoke_test` | `exchange_tests` |
| `exchange_cli_starts` | `exchange_cli` |
| `exchange_trades_match` | `exchange_trades` |
| `exchange_partial_fills` | `exchange_partial` |
| `exchange_price_time` | `exchange_pt` |
| `comprehensive_tests` | `comprehensive_tests` |
| `exchange_multi_book` | `exchange_multi_book` |

The CLI startup test passes `tests/scenarios/startup.txt` to the CLI and checks the output against `startup_output.txt`. The [benchmark validation checks](#build-and-run) run separately from CTest.

### Run individual test executables

```bash
./build/exchange_tests
./build/exchange_trades
./build/exchange_partial
./build/exchange_pt
./build/comprehensive_tests
./build/exchange_multi_book
```

### Order-book and matching tests

The C++ test programs cover the following behaviours.

- Valid and invalid order insertion.
- Duplicate order ID rejection.
- Best bid and ask retrieval.
- Full trade execution.
- Non-crossing orders.
- Partial fills.
- Multiple executions from a single submission.
- Matching across multiple price levels.
- FIFO matching at equal prices.
- Cancellation of resting bids and asks.
- Cancellation after partial execution.
- Preservation of matching priority after cancellation.

### Comprehensive regression testing

`tests/test_comprehensive.cpp` contains nine independent regression scenarios.

| Scenario | Behaviour tested |
| --- | --- |
| Exact price crossing | Compatible orders execute at the resting price. |
| Non-crossing orders | Both orders remain resting without execution. |
| Multiple price levels | Better prices execute first. |
| FIFO after partial fills | A partially filled resting order retains its priority. |
| Incoming residual quantity | The remainder rests at the incoming limit price. |
| Rejected submissions | Invalid and duplicate submissions preserve existing book state. |
| Cancellation after partial execution | Only the unfilled remainder is removed. |
| Unsuccessful cancellation | Unknown and previously cancelled IDs leave unrelated orders unchanged. |
| Multi-operation state integrity | Consecutive submissions produce the expected executions and final book state. |

### Exchange testing

`tests/test_exchange.cpp` covers exchange-level functionality.

- Stock registration.
- Duplicate stock rejection.
- Stock existence checks.
- Registered stock counts.
- Stock-specific order submission.
- Stock-specific cancellation.
- Order-book retrieval.
- Exchange-wide trade history.
- Filtered trade history.
- Trading volume calculations.

## CLI integration scenarios

The `tests/scenarios/` directory contains scripted command-line sessions and their corresponding expected output.

These scenarios exercise the application through its standard input and output streams, including command parsing, exchange operations and displayed results.

| Input file | Expected output |
| --- | --- |
| `full_session.txt` | `full_session_output.txt` |
| `invalid_inputs.txt` | `invalid_inputs_output.txt` |

Run the two comparisons below separately from the startup scenario registered with CTest.

### Full trading session

Run the complete trading scenario.

```bash
./build/exchange_cli < tests/scenarios/full_session.txt
```

This scenario exercises:

- Registration of AAPL, MSFT and NVDA.
- Multiple resting orders.
- Order-book display.
- Price–time priority.
- Partial fills.
- Multiple executions.
- Order cancellation.
- Independent stock order books.
- Stock-specific trade history.
- Exchange-wide trade history.
- Empty order books.

The expected final exchange-wide summary is:

```text
Total trades: 3
Total volume: 220
```

### Invalid input scenario

```bash
./build/exchange_cli < tests/scenarios/invalid_inputs.txt 2>&1
```

This scenario exercises:

- Unknown commands.
- Missing arguments.
- Unexpected additional arguments.
- Duplicate stock registration.
- Negative and zero numeric values.
- Malformed numeric input.
- Out-of-range integer values.
- Unregistered stock symbols.
- Unknown order cancellations.
- Invalid arguments supplied to `help` and `quit`.
- Continued operation after rejected commands.

The final order book and trade history remain empty, demonstrating that the rejected requests did not introduce unintended orders or executions.

### Compare actual and expected output

On systems with `diff`, both scenarios can be checked directly without creating temporary output files.

```bash
./build/exchange_cli < tests/scenarios/full_session.txt 2>&1 \
    | diff -u tests/scenarios/full_session_output.txt -
```

```bash
./build/exchange_cli < tests/scenarios/invalid_inputs.txt 2>&1 \
    | diff -u tests/scenarios/invalid_inputs_output.txt -
```

The `2>&1` redirection combines standard error and standard output so that error messages are included in the comparison.

When the actual and expected outputs are identical, `diff` produces no output and returns exit code `0`.

## Benchmarks

The benchmark submits synthetic limit orders directly to the exchange for a single symbol, `AAPL`. Each replay starts with a fresh exchange and an empty order book. The benchmark generates and validates the workload before timing begins. Stock registration and reporting also take place outside the timed sections.

### Build and run

Use a separate Release build for performance measurements. Debug builds can run consistency checks after order-book changes, which adds work to the timed path.

```bash
cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release
cmake --build build-release --target exchange_benchmark
./build-release/exchange_benchmark --standard
```

Choose one mode per invocation. The benchmark runs its own validation checks before timing and exits with a non-zero status if a check fails.

| Mode | Behaviour |
| --- | --- |
| `--standard` | Measure throughput and individual submission latency for 10,000 orders per workload. |
| `--scaling` (default) | Compare five order counts per workload and export the results to CSV. |
| `--all` | Run the standard report followed by the scaling experiment. |
| `--validate` | Check order generation, workload execution patterns, percentiles and scaling calculations without running the timed experiments. |
| `--help` | Show usage and exit. |

### Workloads

| Workload | Order sequence | Trades per 10,000 orders | Final resting orders |
| --- | --- | ---: | ---: |
| `Mixed` | Random buys and sells with overlapping prices from 9,900 to 10,100 ticks. | Varies | Varies |
| `InsertOnly` | Bids at 9,900–9,999 ticks and asks at 10,001–10,100 ticks. | 0 | 10,000 |
| `FullMatch` | Alternate a buy and a sell of 100 shares at the same price. | 5,000 | 0 |
| `PartialFill` | A resting buy of 100 shares fills against successive sells of 30, 30 and 40 shares. | 7,500 | 0 |
| `MultiMatch` | A single buy of 100 shares fills against three resting sells at successive price levels. | 7,500 | 0 |

The two random workloads use seed `42` and quantities of 1–100 shares. The other three repeat fixed sequences. `PartialFill` and `MultiMatch` produce the same number of trades, but the latter concentrates three executions in a single submission.

### Throughput and latency

The standard report measures the same order sequence twice using `std::chrono::steady_clock`.

- **Throughput** times the entire submission loop, including order construction and acceptance checks. Dividing the order count by elapsed seconds gives orders per second.
- **Latency** times each call to `Exchange::submitOrder()` separately. The report shows the first ten samples, then the minimum, maximum, mean, P50, P95 and P99 across all samples in nanoseconds.

P50 is the median. P99 describes the upper tail of the distribution. For example, a P99 of 4,000 ns means roughly 99% of submissions finished within 4 microseconds. The benchmark uses linear interpolation between sorted samples. Clock overhead can affect short calls, so the mean latency can differ from the amortised time per order in the throughput report.

### Scaling experiment

```bash
./build-release/exchange_benchmark --scaling
```

**Both `--scaling` and `--all` overwrite `scaling_results.csv` in the current working directory.** Running without arguments also selects `--scaling`.

Each workload runs at 2,500, 5,000, 10,000, 20,000 and 40,000 orders. For each combination, the benchmark generates and validates the orders once, discards one warm-up run and records five trials. Each trial repeats the entire sequence until it accumulates at least 10 ms of timed work, then divides that time by the number of replays.

The CSV contains one header and 25 data rows.

```csv
workload,order_count,min_seconds,median_seconds,max_seconds,orders_per_second,ns_per_order
```

The three time columns summarise the five trial averages in seconds per complete replay. The benchmark divides the order count by the median time to get orders per second. Dividing the median time by the order count and multiplying by 10⁹ gives nanoseconds per order. The console also reports the empirical growth exponent `p` between consecutive sizes for each workload.

```text
p = log2(current median time / previous median time)
```

Because each step doubles the order count, `p` near 1 means elapsed time roughly doubled and `p` near 2 means it roughly quadrupled. This describes the measured range. It does not establish asymptotic complexity.

For comparisons across commits, record the CPU, compiler, standard library, build configuration and commit hash alongside each CSV. Keep the machine load and workload settings consistent.

## Implementation trade-offs

The current implementation prioritises understandable matching logic and straightforward data structures.

Each order book uses sorted vectors, while the exchange uses an unordered map to associate stock symbols with their respective order books.

### Approximate time complexity

| Operation | Implementation | Complexity |
| --- | --- | --- |
| Find a stock | `std::unordered_map::find` | O(1) average |
| Retrieve best bid or ask | Access the first vector element | O(1) |
| Retrieve order counts | `std::vector::size` | O(1) |
| Find an order by ID | Linear search | O(n) |
| Check for duplicate IDs | Scan both order vectors | O(n) |
| Insert a resting order | Append and `std::stable_sort` | Typically O(n log n) |
| Update a partially filled order | Modify its quantity | O(1) |
| Remove a fully filled best order | Erase the first vector element | O(n) |
| Cancel a resting order | Linear search and vector erasure | O(n) |
| Match against multiple resting orders | Repeated matching and erasure | Up to O(kn) |
| Append a trade record | Vector insertion | Amortised O(1) |
| Retrieve exchange-wide trade history by reference | Return a const reference | O(1) |
| Filter trade history by stock | Scan the trade history | O(t) |
| Calculate stock-specific trading volume | Scan the trade history | O(t) |
| Display an order book | Iterate over resting orders | O(n) |

Where:

- `n` is the number of resting orders in a stock's order book.
- `k` is the number of matched resting orders.
- `t` is the total number of recorded trades.

The matching complexity excludes any final insertion of an incoming remainder. These estimates also exclude additional assertion-based consistency checks and assume bounded symbol lengths.

`std::stable_sort` may require O(n log² n) comparisons when sufficient temporary memory is unavailable.

### Performance considerations

The current vector-based implementation provides contiguous storage and constant-time access to the highest-priority order.

Its main performance limitations are:

- Re-sorting a vector after each resting order insertion.
- Shifting elements when removing orders from the front of a vector.
- Linear searches for duplicate IDs and cancellation requests.
- Scanning the entire trade history for stock-specific queries.
- Copying matching records when returning filtered trade history.

The [scaling experiment](#scaling-experiment) makes the cost of book growth visible. In `InsertOnly`, every order stays on the book. In `FullMatch`, every second order empties the book. Comparing the two helps distinguish the cost of maintaining a growing book from the cost of matching against a single resting order.

## Current limitations

- All exchange state exists in memory and is lost when the application exits.
- Only limit orders are supported.
- Order cancellation removes the entire remaining quantity.
- Order modification and amend/replace operations are unavailable.
- Stock symbols are case-sensitive and have no enforced market-specific naming convention.
- The application processes commands sequentially.
- There is no persistent trade storage or session recovery.
- There is no networking or live market-data integration.
- There are no user accounts, account balances, positions or transaction fees.
- There are no production-level risk controls or concurrency guarantees.
- Arithmetic overflow handling is incomplete across the core library.
- The full-session and invalid-input scenarios run separately from CTest.
- Benchmarks cover single-symbol, sequential order submission. They exclude CLI parsing, cancellations and network latency.

## Potential next steps

### Correctness and testing

- Integrate CLI scenario comparisons into CTest.
- Expand numerical boundary and overflow tests.
- Add randomised order-submission and cancellation tests.
- Test larger order books and longer trading sessions.
- Expand internal consistency and quantity-conservation checks.
- Introduce compiler sanitizers during development.

### Matching-engine performance

- Compare alternative order-book implementations against the vector-based benchmark baseline.
- Investigate price-level order-book structures.
- Evaluate FIFO queues for orders at individual price levels.
- Investigate indexed order lookup for faster cancellation.
- Reduce unnecessary sorting and element movement.
- Evaluate more efficient stock-specific trade-history queries.

### Exchange functionality

- Order modification and replacement.
- Market orders.
- Additional order types and execution policies.
- Stock listing commands.
- Trade timestamps and unique execution IDs.
- Volume-weighted average price calculations.
- Market statistics and depth-of-market reporting.

### Systems programming

- Persistent order and trade storage.
- Event logging and deterministic replay.
- Session recovery.
- Network-based client communication.
- Concurrency and thread-safety considerations.
- Profile allocation, sorting and order lookup costs across workloads.

## Engineering focus

- **C++20** — value semantics, object lifetimes, const-correctness, strongly typed enumerations and `std::optional`.
- **Exchange design** — independent order books, integer price ticks, matching priority and explicit submission results.
- **Correctness** — input validation, overflow checks, internal invariants and regression tests.
- **Performance** — workload design, latency distributions, repeated measurements and empirical scaling analysis.

---

**Mini Stock Exchange is an educational software engineering project. It is unsuitable for real-money trading.**

## License

This project is licensed under the [MIT License](LICENSE).

Copyright (c) 2026 Jake Dimitri
