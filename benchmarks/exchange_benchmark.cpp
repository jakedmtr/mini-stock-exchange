#include "exchange/Exchange.hpp"

#include <iostream>
#include <random>
#include <vector>
#include <cstddef>
#include <chrono>
#include <stdexcept>
#include <ratio>
#include <algorithm>
#include <iomanip>
#include <numeric>
#include <cmath>
#include <array>
#include <string_view>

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
             << "Order Generation Benchmark\n"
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
        
        constexpr std::array<int, 4> quantities{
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
        if (elapsedSeconds <= 0.0)
        {
            throw std::runtime_error("No measurable elapsed time");
        }

        const double ordersPerSecond = orders.size() / elapsed.count();
        const double nanosecondsPerOrder =
        (elapsedSeconds / ordersProcessed) * 1e9;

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

    double calculatePercentile(
        const std::vector<double>& latencies,
        double percentile
    )
    {
        if (latencies.empty())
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

        const double index = (latencies.size() - 1) * percentile;

        const auto lower = static_cast<std::size_t>(std::floor(index));
        const auto upper = static_cast<std::size_t>(std::ceil(index));

        const double weight = index - std::floor(index);

        return std::lerp(
            latencies[lower],
            latencies[upper],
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
        const double mean = std::accumulate(sortedLatencies.begin(), 
        sortedLatencies.end(), 0.0) / sampleCount;
    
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
        
        if (!validateWorkload(type, workload))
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

} // namespace exchange

int main()
{
    cout << "Mini Stock Exchange Benchmark\n";

    try
    {
        if (!exchange::validateGenerator())
        {
            cerr << "Generator validation failed.\n";
            return 1;
        }

        constexpr std::size_t count = 10'000;
        constexpr unsigned int seed = 42;

        constexpr std::array workloads{
            exchange::WorkloadType::Mixed,
            exchange::WorkloadType::InsertOnly,
            exchange::WorkloadType::FullMatch,
            exchange::WorkloadType::PartialFill,
            exchange::WorkloadType::MultiMatch
        };

        for (const auto workload : workloads)
        {
            exchange::runBenchmark(workload, count, seed);
        }
    }
    catch (const std::exception& error)
    {
        cerr << "Benchmark failed: " << error.what() << '\n';
        return 1;
    }

    return 0;
}