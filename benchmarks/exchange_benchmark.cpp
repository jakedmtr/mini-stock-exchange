// Mini Stock Exchange | Lesson 13: benchmark and scaling experiment
// Build: cmake --build build-release --target exchange_benchmark
// Run:   ./build-release/exchange_benchmark --help
//
// Reproduce a baseline with the same Release build, CPU, compiler, standard
// library and seed. Record those details and the Git commit with the CSV.
// The mixed and insert-only generators use standard library distributions.
// The three matching scenarios repeat fixed sequences of two or four orders.
//
// Throughput includes order construction, submission and status checks.
// Latency times submitOrder alone in a separate run. Clock overhead can be
// significant for short calls. Neither measurement includes order generation,
// printing or the validation pass. Each replay begins with an empty book.

#include "exchange/Exchange.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <exception>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <locale>
#include <numeric>
#include <random>
#include <ratio>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

using std::cout;
using std::cerr;

namespace exchange
{
    struct BenchmarkOrder
    {
        Side side;
        PriceTicks price;
        Quantity quantity;

        bool operator==(const BenchmarkOrder&) const = default;
    };

    struct ThroughputResult
    {
        std::size_t ordersProcessed;
        double elapsedSeconds;
        double ordersPerSecond;
        double nanosecondsPerOrder;
    };

    struct LatencyStatistics
    {
        std::size_t sampleCount;
        double minimum;
        double maximum;
        double mean;
        double p50;
        double p95;
        double p99;
    };

    enum class WorkloadType
    {
        Mixed,
        InsertOnly,
        FullMatch,
        PartialFill,
        MultiMatch
    };

    struct ScalingResult
    {
        WorkloadType workload;
        std::size_t orderCount;
        double minimumSeconds;
        double medianSeconds;
        double maximumSeconds;
        double ordersPerSecond;
        double nanosecondsPerOrder;
    };

    constexpr std::array workloads{
        WorkloadType::Mixed,
        WorkloadType::InsertOnly,
        WorkloadType::FullMatch,
        WorkloadType::PartialFill,
        WorkloadType::MultiMatch
    };
    constexpr std::array<std::size_t, 5> orderCounts{
        2'500, 5'000, 10'000, 20'000, 40'000
    };
    constexpr unsigned int experimentSeed = 42;
    constexpr std::size_t repetitionsPerSize = 5;

    // Workload generation and validation
    std::vector<BenchmarkOrder> generateMixedOrders(
        std::size_t count,
        unsigned int seed
    )
    {
        if (count == 0)
        {
            return {};
        }

        std::vector<BenchmarkOrder> orders;
        orders.reserve(count);

        std::mt19937 generator{seed};

        std::bernoulli_distribution side{0.50};
        std::uniform_int_distribution<PriceTicks> price{9'900, 10'100};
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

    bool validateGenerator()
    {
        cout << "\n==========================\n"
             << "Order Generator Validation\n"
             << "==========================\n\n";

        constexpr std::size_t count = 100'000;
        constexpr unsigned int seed = 42;

        int failures = 0;

        const auto check = [&](bool passed, const char* label) {
            cout << (passed ? "[PASS] " : "[FAIL] ")
                << label << '\n';

            if (!passed) {
                ++failures;
            }
        };

        // Test 1: Generate zero orders
        check(generateMixedOrders(0, seed).empty(), "0 orders");

        // Test 2: Generate ten orders
        check(generateMixedOrders(10, seed).size() == 10, "10 orders");

        // Test 3: Generate 100,000 orders
        const auto orders = generateMixedOrders(count, seed);

        check(orders.size() == count, "100,000 orders");

        // Test 4: Same seed produces identical orders
        check(orders == generateMixedOrders(count, seed),
            "Seed 42 repeats exactly");

        // Test 5: Different seed produces a different sequence
        check(orders != generateMixedOrders(count, 123),
            "Seed 123 changes the sequence");

        bool pricesValid = true;
        bool quantitiesValid = true;

        std::size_t buys = 0;
        std::size_t sells = 0;

        // Validate all orders in a single pass
        for (const auto& order : orders) {
            if (order.price < 9'900 || order.price > 10'100) {
                pricesValid = false;
            }

            if (order.quantity < 1 || order.quantity > 100) {
                quantitiesValid = false;
            }

            if (order.side == Side::Buy) {
                ++buys;
            } else if (order.side == Side::Sell) {
                ++sells;
            }
        }

        // Test 6: Price bounds
        check(pricesValid, "Prices in [9900, 10100] ticks");

        // Test 7: Quantity bounds
        check(quantitiesValid, "Quantities in [1, 100]");

        // Test 8: Approximately equal side distribution
        check(orders.size() == count &&
            buys + sells == count &&
            buys >= 49'000 && buys <= 51'000,
            "49-51% each side");

        cout << "Buys: " << buys
            << " | Sells: " << sells
            << " | Failed checks: " << failures << '\n';

        return failures == 0;
    }

    std::vector<BenchmarkOrder> generateInsertOnlyOrders(
        std::size_t count,
        unsigned int seed
    )
    {
        if (count == 0)
        {
            return {};
        }

        std::vector<BenchmarkOrder> orders;
        orders.reserve(count);

        std::mt19937 generator{seed};

        std::bernoulli_distribution side{0.50};
        std::uniform_int_distribution<PriceTicks> buyPrice{9'900, 9'999};
        std::uniform_int_distribution<PriceTicks> sellPrice{10'001, 10'100};
        std::uniform_int_distribution<Quantity> quantity{1, 100};

        for (std::size_t i = 0; i < count; ++i)
        {
            const bool isBuy = side(generator);

            orders.push_back({
                isBuy ? Side::Buy : Side::Sell,
                isBuy ? buyPrice(generator) : sellPrice(generator),
                quantity(generator)
            });
        }

        return orders;
    }

    std::vector<BenchmarkOrder> generateFullMatchOrders(
        std::size_t count
    )
    {
        if (count == 0)
        {
            return {};
        }

        std::vector<BenchmarkOrder> orders;
        orders.reserve(count);

        constexpr PriceTicks price{10'000};
        constexpr Quantity quantity{100};

        for (std::size_t i = 0; i < count; ++i)
        {
            orders.push_back({
                i % 2 == 0 ? Side::Buy : Side::Sell,
                price,
                quantity
            });
        }

        return orders;
    }

    std::vector<BenchmarkOrder> generatePartialFillOrders(
        std::size_t count
    )
    {
        if (count == 0)
        {
            return {};
        }

        std::vector<BenchmarkOrder> orders;
        orders.reserve(count);

        constexpr PriceTicks price{10'000};

        constexpr std::array<Quantity, 4> quantities{
            100, 30, 30, 40
        };

        for (std::size_t i = 0; i < count; ++i)
        {
            orders.push_back({
                i % 4 == 0 ? Side::Buy : Side::Sell,
                price,
                quantities[i % quantities.size()]
            });
        }

        return orders;
    }

    std::vector<BenchmarkOrder> generateMultiMatchOrders(
        std::size_t count
    )
    {
        if (count == 0)
        {
            return {};
        }

        std::vector<BenchmarkOrder> orders;
        orders.reserve(count);

        constexpr std::array pattern{
            BenchmarkOrder{Side::Sell, 10'000, 30},
            BenchmarkOrder{Side::Sell, 10'001, 30},
            BenchmarkOrder{Side::Sell, 10'002, 40},
            BenchmarkOrder{Side::Buy,  10'002, 100}
        };

        for (std::size_t i = 0; i < count; ++i)
        {
            orders.push_back(pattern[i % pattern.size()]);
        }

        return orders;
    }

    std::vector<BenchmarkOrder> generateWorkload(
        WorkloadType type,
        std::size_t count,
        unsigned int seed
    )
    {
        switch (type)
        {
            case WorkloadType::Mixed:
                return generateMixedOrders(count, seed);

            case WorkloadType::InsertOnly:
                return generateInsertOnlyOrders(count, seed);

            case WorkloadType::FullMatch:
                return generateFullMatchOrders(count);

            case WorkloadType::PartialFill:
                return generatePartialFillOrders(count);

            case WorkloadType::MultiMatch:
                return generateMultiMatchOrders(count);
        }

        throw std::invalid_argument("Unsupported workload type");
    }

    bool validateWorkload(
        WorkloadType type,
        const std::vector<BenchmarkOrder>& orders
    )
    {
        if (orders.empty())
        {
            return false;
        }

        Exchange market;
        const std::string ticker{"AAPL"};

        if (!market.addStock(ticker))
        {
            return false;
        }

        OrderId nextId = 1;

        std::size_t totalTrades = 0;

        // Expected number of trades per submission
        constexpr std::array<std::size_t, 4> partialFillPattern{
            0, 1, 1, 1
        };

        constexpr std::array<std::size_t, 4> multiMatchPattern{
            0, 0, 0, 3
        };

        // Submit and validate individual orders
        for (std::size_t i = 0; i < orders.size(); ++i)
        {
            const auto& order = orders[i];

            const Order currentOrder{
                nextId++,
                order.side,
                order.price,
                order.quantity
            };

            const auto result = market.submitOrder(ticker, currentOrder);

            if (!result || result->status != SubmissionStatus::Accepted)
            {
                return false;
            }

            const auto tradeCount = result->trades.size();

            totalTrades += tradeCount;

            if (type == WorkloadType::FullMatch && tradeCount != i % 2)
            {
                return false;
            }

            // Validate individual execution patterns
            if (type == WorkloadType::PartialFill &&
                tradeCount != partialFillPattern[i % partialFillPattern.size()])
            {
                return false;
            }

            if (type == WorkloadType::MultiMatch &&
                tradeCount != multiMatchPattern[i % multiMatchPattern.size()])
            {
                return false;
            }
        }

        // Inspect the final order book
        const auto* book = market.findOrderBook(ticker);

        if (!book)
        {
            return false;
        }

        const std::size_t restingOrders =
            book->bidCount() + book->askCount();

        const std::size_t count = orders.size();

        // Validate aggregate workload behaviour
        switch (type)
        {
            case WorkloadType::Mixed:
                // The number of trades varies. A completed continuous match
                // must leave a strictly positive spread when both sides exist.
                if (const auto bid = book->bestBid())
                {
                    const auto ask = book->bestAsk();
                    return !ask || *bid < *ask;
                }
                return true;

            case WorkloadType::InsertOnly:
                return totalTrades == 0 &&
                       restingOrders == count;

            case WorkloadType::FullMatch:
                return totalTrades == count / 2 &&
                       restingOrders == 0;

            case WorkloadType::PartialFill:
            case WorkloadType::MultiMatch:
                return totalTrades == (count / 4) * 3 &&
                       restingOrders == 0;
        }

        return false;
    }

    // Separate throughput and per-submission latency measurements
    ThroughputResult runThroughputBenchmark(
        const std::vector<BenchmarkOrder>& orders
    )
    {
        if (orders.empty())
        {
            throw std::invalid_argument(
                "Benchmark requires at least one order"
            );
        }

        Exchange market;

        const std::string ticker{"AAPL"};

        if (!market.addStock(ticker))
        {
            throw std::runtime_error(
                "Benchmark stock submission to exchange failed"
            );
        }

        OrderId nextId = 1;

        using Clock = std::chrono::steady_clock;
        const auto start = Clock::now();

        for (const auto& order : orders)
        {
            const Order currentOrder{
                nextId++,
                order.side,
                order.price,
                order.quantity
            };

            const auto orderResult = market.submitOrder(ticker, currentOrder);

            if (!orderResult || orderResult->status
                 != SubmissionStatus::Accepted)
            {
                throw std::runtime_error("Benchmark order submission failed");
            }
        }

        const auto end = Clock::now();
        const std::chrono::duration<double> elapsed = end - start;

        const std::size_t ordersProcessed = orders.size();
        const double elapsedSeconds = elapsed.count();

        // Guard against elapsed duration of zero before calculating throughput
        if (!std::isfinite(elapsedSeconds) || elapsedSeconds <= 0.0)
        {
            throw std::runtime_error("No measurable elapsed time");
        }

        const double n = static_cast<double>(ordersProcessed);
        const double ordersPerSecond = n / elapsedSeconds;
        const double nanosecondsPerOrder = (elapsedSeconds / n) * 1e9;

        return ThroughputResult{
            ordersProcessed,
            elapsedSeconds,
            ordersPerSecond,
            nanosecondsPerOrder
        };
    }

    void printThroughputResult(
        const ThroughputResult& result,
        unsigned int seed
    )
    {
        cout << "\n====================\n"
             << "Throughput Benchmark\n"
             << "====================\n\n";
        cout << "Symbol: AAPL\n";
        cout << "Seed: " << seed << '\n';

        cout << "\nOrders processed: " << result.ordersProcessed << '\n';
        cout << "Elapsed time: " << result.elapsedSeconds << " s\n";
        cout << "Throughput: " << result.ordersPerSecond << " orders/s\n";
        cout << "Time per order: " << result.nanosecondsPerOrder << " ns\n";
    }

    std::vector<double> runLatencyBenchmark(
        const std::vector<BenchmarkOrder>& orders
    )
    {
        if (orders.empty())
        {
            throw std::invalid_argument(
                "Benchmark requires at least one order"
            );
        }

        using Nanoseconds = std::chrono::duration<double, std::nano>;
        using Clock = std::chrono::steady_clock;

        Exchange market;

        const std::string ticker{"AAPL"};

        if (!market.addStock(ticker))
        {
            throw std::runtime_error(
                "Benchmark stock submission to exchange failed"
            );
        }

        OrderId nextId = 1;

        std::vector<double> latencies{};
        latencies.reserve(orders.size());

        for (const auto& order : orders)
        {
            const Order currentOrder{
                nextId++,
                order.side,
                order.price,
                order.quantity
            };

            const auto start = Clock::now();

            const auto orderResult = market.submitOrder(ticker, currentOrder);

            const auto end = Clock::now();
            const Nanoseconds elapsed = end - start;

            if (!orderResult || orderResult->status
                 != SubmissionStatus::Accepted)
            {
                throw std::runtime_error("Benchmark order submission failed");
            }

            latencies.push_back(elapsed.count());
        }

        return latencies;
    }

    void printLatencyResult(const std::vector<double>& latencies)
    {
        constexpr std::size_t maxRows = 10;
        const auto rows = std::min(latencies.size(), maxRows);

        cout << "\n=================\n"
             << "Latency Benchmark\n"
             << "=================\n\n"
             << "Samples collected: " << latencies.size() << "\n\n";

        const auto flags = cout.flags();
        cout << std::left << std::setw(12) << "Order ID" << "Latency (ns)\n";

        for (std::size_t i = 0; i < rows; ++i)
        {
            cout << std::setw(12) << (i + 1) << latencies[i] << '\n';
        }

        cout.flags(flags);
    }

    // Linear interpolation on ascending samples (Type 7).
    double calculatePercentile(
        const std::vector<double>& sortedValues,
        double percentile
    )
    {
        if (sortedValues.empty())
        {
            throw std::invalid_argument(
                "Empty vector"
            );
        }

        if (percentile < 0.0 ||
            percentile > 1.0 ||
            !(std::isfinite(percentile)))
        {
            throw std::invalid_argument(
                "Percentile out of range"
            );
        }

        const double index = static_cast<double>(sortedValues.size() - 1) * percentile;

        const auto lower = static_cast<std::size_t>(std::floor(index));
        const auto upper = static_cast<std::size_t>(std::ceil(index));

        const double weight = index - std::floor(index);

        return std::lerp(
            sortedValues[lower],
            sortedValues[upper],
            weight
        );
    }

    LatencyStatistics calculateLatencyStatistics(
        const std::vector<double>& latencies
    )
    {
        if (latencies.empty())
        {
            throw std::invalid_argument(
                "Empty vector"
            );
        }

        // Make a copy and sort it for calculating statistics
        auto sortedLatencies = latencies;
        std::sort(sortedLatencies.begin(), sortedLatencies.end());

        const std::size_t sampleCount = sortedLatencies.size();
        const double minimum = sortedLatencies.front();
        const double maximum = sortedLatencies.back();
        const double sum = std::accumulate(sortedLatencies.begin(), sortedLatencies.end(), 0.0);
        const double mean = sum / static_cast<double>(sampleCount);

        const double p50 = calculatePercentile(sortedLatencies, 0.50);
        const double p95 = calculatePercentile(sortedLatencies, 0.95);
        const double p99 = calculatePercentile(sortedLatencies, 0.99);

        const LatencyStatistics statistics = {
            sampleCount,
            minimum,
            maximum,
            mean,
            p50,
            p95,
            p99
        };

        return statistics;
    }

    void printLatencyStatistics(const LatencyStatistics& statistics)
    {
        const auto flags = cout.flags();
        const auto precision = cout.precision();

        constexpr int width = 16;

        cout << "\n==================\n"
            << "Latency Statistics\n"
            << "==================\n\n";

        cout << std::left << std::fixed << std::setprecision(2);

        cout << std::setw(width) << "Samples:" << statistics.sampleCount << "\n\n";

        cout << std::setw(width) << "Minimum:" << statistics.minimum << " ns\n"
            << std::setw(width) << "Maximum:" << statistics.maximum << " ns\n"
            << std::setw(width) << "Mean:"    << statistics.mean    << " ns\n\n";

        cout << std::setw(width) << "P50:" << statistics.p50 << " ns\n"
            << std::setw(width) << "P95:" << statistics.p95 << " ns\n"
            << std::setw(width) << "P99:" << statistics.p99 << " ns\n";

        cout.flags(flags);
        cout.precision(precision);
    }

    std::string_view workloadName(WorkloadType type)
    {
        switch (type)
        {
            case WorkloadType::Mixed:
                return "Mixed";

            case WorkloadType::InsertOnly:
                return "InsertOnly";

            case WorkloadType::FullMatch:
                return "FullMatch";

            case WorkloadType::PartialFill:
                return "PartialFill";

            case WorkloadType::MultiMatch:
                return "MultiMatch";
        }

        throw std::invalid_argument("Unsupported workload type");
    }

    void runBenchmark(
        WorkloadType type,
        std::size_t count,
        unsigned int seed
    )
    {
        cout << "\nWorkload: " << workloadName(type) << '\n';

        const auto workload = generateWorkload(type, count, seed);

        if (workload.size() != count || !validateWorkload(type, workload))
        {
            throw std::invalid_argument(
                "Invalid workload: " + std::string{workloadName(type)}
            );
        }

        const auto throughput = runThroughputBenchmark(workload);
        const auto latencies = runLatencyBenchmark(workload);
        const auto statistics = calculateLatencyStatistics(latencies);

        printThroughputResult(throughput, seed);
        printLatencyResult(latencies);
        printLatencyStatistics(statistics);
    }

    // Scaling measures the whole submission loop. Each call constructs a fresh
    // exchange, but only the loop time reported by runThroughputBenchmark counts.
    double measureThroughputTrial(const std::vector<BenchmarkOrder>& orders)
    {
        constexpr double minimumTrialSeconds = 0.010;
        double totalSeconds = 0.0;
        std::size_t executions = 0;

        do
        {
            totalSeconds += runThroughputBenchmark(orders).elapsedSeconds;
            ++executions;
        } while (totalSeconds < minimumTrialSeconds);

        return totalSeconds / static_cast<double>(executions);
    }

    // Each observation is the mean time for one complete replay within a trial.
    // The median gives equal weight to each trial, regardless of its replay count.
    ScalingResult summariseTrials(
        WorkloadType type,
        std::size_t count,
        std::vector<double> times
    )
    {
        if (count == 0 || times.empty() ||
            !std::all_of(times.begin(), times.end(), [](double t) {
                return std::isfinite(t) && t > 0.0;
            }))
        {
            throw std::invalid_argument("Expected orders and positive, finite trial times");
        }

        std::sort(times.begin(), times.end());
        const double median = calculatePercentile(times, 0.50);
        const double n = static_cast<double>(count);

        return ScalingResult{
            type, count, times.front(), median, times.back(),
            n / median, (median / n) * 1e9
        };
    }

    ScalingResult runScalingBenchmark(
        WorkloadType type,
        std::size_t count,
        unsigned int seed,
        std::size_t repetitions
    )
    {
        if (count == 0 || count % 4 != 0 || repetitions == 0)
        {
            throw std::invalid_argument(
                "Scaling requires a positive multiple of four orders and at least one trial"
            );
        }

        const auto orders = generateWorkload(type, count, seed);
        if (orders.size() != count || !validateWorkload(type, orders))
        {
            throw std::runtime_error("Invalid workload: " + std::string{workloadName(type)});
        }

        std::vector<double> times;
        times.reserve(repetitions);
        runThroughputBenchmark(orders); // Discard one warm-up per workload and size.

        for (std::size_t i = 0; i < repetitions; ++i)
        {
            times.push_back(measureThroughputTrial(orders));
        }

        return summariseTrials(type, count, std::move(times));
    }

    std::vector<ScalingResult> runScalingExperiment()
    {
        std::vector<ScalingResult> results;
        results.reserve(workloads.size() * orderCounts.size());

        cout << "\nScaling experiment | seed " << experimentSeed
             << " | " << repetitionsPerSize << " trials per size\n";

        for (const auto type : workloads)
        {
            for (const auto count : orderCounts)
            {
                cout << "Running " << workloadName(type) << " with " << count
                     << " orders...\n" << std::flush;
                results.push_back(runScalingBenchmark(
                    type, count, experimentSeed, repetitionsPerSize
                ));
            }
        }
        return results;
    }

    void exportScalingResults(
        const std::vector<ScalingResult>& results,
        const std::string& filename
    )
    {
        std::ofstream file(filename);
        if (!file)
        {
            throw std::runtime_error("Cannot open CSV for writing: " + filename);
        }

        file.imbue(std::locale::classic());
        file << std::setprecision(std::numeric_limits<double>::max_digits10)
             << "workload,order_count,min_seconds,median_seconds,max_seconds,"
                "orders_per_second,ns_per_order\n";

        for (const auto& row : results)
        {
            file << workloadName(row.workload) << ',' << row.orderCount << ','
                 << row.minimumSeconds << ',' << row.medianSeconds << ','
                 << row.maximumSeconds << ',' << row.ordersPerSecond << ','
                 << row.nanosecondsPerOrder << '\n';
        }

        // A buffered write can fail only when the final bytes reach the device.
        file.close();
        if (!file)
        {
            throw std::runtime_error("Could not finish writing CSV: " + filename);
        }
    }

    // p describes growth between neighbouring measurements of the same workload.
    // Timing noise and changes in book depth can affect this empirical estimate.
    void printScalingResults(const std::vector<ScalingResult>& results)
    {
        const auto flags = cout.flags();
        const auto precision = cout.precision();
        cout << "\n" << std::left << std::setw(14) << "Workload"
             << std::right << std::setw(9) << "Orders" << std::setw(14) << "Median ms"
             << std::setw(15) << "Orders/s" << std::setw(14) << "ns/order"
             << std::setw(9) << "p" << '\n' << std::fixed;

        const ScalingResult* previous = nullptr;
        for (const auto& row : results)
        {
            cout << std::left << std::setw(14) << workloadName(row.workload)
                 << std::right << std::setw(9) << row.orderCount
                 << std::setprecision(4) << std::setw(14) << row.medianSeconds * 1e3
                 << std::setprecision(0) << std::setw(15) << row.ordersPerSecond
                 << std::setprecision(2) << std::setw(14) << row.nanosecondsPerOrder;

            if (previous && previous->workload == row.workload &&
                row.orderCount > previous->orderCount)
            {
                const double sizeRatio = static_cast<double>(row.orderCount)
                                       / static_cast<double>(previous->orderCount);
                const double timeRatio = row.medianSeconds / previous->medianSeconds;
                cout << std::setw(9) << std::log2(timeRatio) / std::log2(sizeRatio);
            }
            else
            {
                cout << std::setw(9) << "-";
            }
            cout << '\n';
            previous = &row;
        }
        cout.flags(flags);
        cout.precision(precision);
        cout << "p = log(time ratio) / log(order count ratio) for adjacent sizes.\n";
    }

    // Fast, deterministic checks for Release builds. They run outside all timers.
    void validateBenchmark()
    {
        if (!validateGenerator())
        {
            throw std::runtime_error("Mixed order generator failed validation");
        }

        for (const auto type : workloads)
        {
            constexpr std::size_t count = 32;
            const auto orders = generateWorkload(type, count, experimentSeed);
            if (!generateWorkload(type, 0, experimentSeed).empty() ||
                orders.size() != count ||
                orders != generateWorkload(type, count, experimentSeed) ||
                !validateWorkload(type, orders))
            {
                throw std::runtime_error("Validation failed for " + std::string{workloadName(type)});
            }
            cout << "[PASS] " << workloadName(type) << " replay\n";
        }

        // Unsorted data with an outlier catches reversed extrema and using
        // the percentile itself as the interpolation weight.
        const std::vector<double> values{10, 1000, 10, 10, 10};
        const auto stats = calculateLatencyStatistics(values);
        if (stats.sampleCount != values.size() || stats.minimum != 10 ||
            stats.maximum != 1000 || stats.mean != 208 || stats.p50 != 10 ||
            std::abs(stats.p95 - 802.0) > 1e-9 || std::abs(stats.p99 - 960.4) > 1e-9)
        {
            throw std::runtime_error("Latency statistics failed validation");
        }

        // Check the median and both unit conversions without depending on CPU speed.
        const auto row = summariseTrials(WorkloadType::Mixed, 1000, {0.25, 1.0, 0.125, 0.75});
        if (row.minimumSeconds != 0.125 || row.medianSeconds != 0.5 ||
            row.maximumSeconds != 1.0 || row.ordersPerSecond != 2000 ||
            row.nanosecondsPerOrder != 500'000)
        {
            throw std::runtime_error("Scaling statistics failed validation");
        }
        cout << "[PASS] Latency percentiles and scaling calculations\n";
    }

    void printUsage()
    {
        cout << "Usage: exchange_benchmark [--scaling | --standard | --validate | --all | --help]\n"
             << "  --scaling   Run five workloads at five sizes (default).\n"
             << "  --standard  Report throughput and latency for 10,000 orders per workload.\n"
             << "  --validate  Check generators, matching patterns and statistics, then exit.\n"
             << "  --all       Run both reports. All modes validate before timing.\n"
             << "  --help      Show this message.\n\n"
             << "Scaling replaces scaling_results.csv in the current working directory.\n"
             << "Each size gets one warm-up and five trials of at least 10 ms each.\n"
             << "CSV times are seconds per replay. Rates use the median of the trial means.\n"
             << "Use a Release build and keep other CPU-intensive work to a minimum.\n";
    }
} // namespace exchange

int main(int argc, char* argv[])
{
    const std::string_view mode = argc > 1 ? argv[1] : "--scaling";
    if (argc > 2 || (mode != "--scaling" && mode != "--standard" &&
                     mode != "--validate" && mode != "--all" && mode != "--help"))
    {
        cerr << "Invalid arguments. Run exchange_benchmark --help for usage.\n";
        return 1;
    }
    if (mode == "--help")
    {
        exchange::printUsage();
        return 0;
    }

    try
    {
        cout << "Mini Stock Exchange Benchmark\n";
        exchange::validateBenchmark();
        if (mode == "--validate")
        {
            return 0;
        }

#ifndef NDEBUG
        cerr << "Warning: assertions are enabled. Use a Release build for measurements.\n";
#endif
        if (mode == "--standard" || mode == "--all")
        {
            for (const auto workload : exchange::workloads)
            {
                exchange::runBenchmark(workload, 10'000, exchange::experimentSeed);
            }
        }

        if (mode == "--scaling" || mode == "--all")
        {
            const auto results = exchange::runScalingExperiment();
            exchange::exportScalingResults(results, "scaling_results.csv");
            exchange::printScalingResults(results);
            cout << "Saved " << results.size() << " rows to scaling_results.csv\n";
        }
    }
    catch (const std::exception& error)
    {
        cerr << "Benchmark failed: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
