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

using std::cout;
using std::cerr;

namespace exchange
{

    struct BenchmarkOrder {
        Side side;
        PriceTicks price;
        Quantity quantity;

        bool operator==(const BenchmarkOrder&) const = default;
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
        check(generateOrders(0, seed).empty(), "0 orders");

        // Test 2: Generate ten orders
        check(generateOrders(10, seed).size() == 10, "10 orders");

        // Test 3: Generate 100,000 orders
        const auto orders = generateOrders(count, seed);

        check(orders.size() == count, "100,000 orders");

        // Test 4: Same seed produces identical orders
        check(orders == generateOrders(count, seed),
            "Seed 42 repeats exactly");

        // Test 5: Different seed produces a different sequence
        check(orders != generateOrders(count, 123),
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

    struct ThroughputResult {
        std::size_t ordersProcessed;
        double elapsedSeconds;
        double ordersPerSecond;
        double nanosecondsPerOrder;
    };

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
        cout << "Workload: Mixed limit orders\n";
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

    struct LatencyStatistics {
      std::size_t sampleCount;
      double minimum;
      double maximum;
      double mean;
      double p50;
      double p95;
      double p99;  
    };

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

} // namespace exchange

int main()
{
    cout << "Mini Stock Exchange Benchmark\n\n";

    try
    {
        if (!exchange::validateGenerator())
        {
            cerr << "Generator validation failed.\n";
            return 1;
        }

        constexpr std::size_t count = 100'000;
        constexpr unsigned int seed = 42;

        const auto orders = exchange::generateOrders(count, seed);

        const auto result = exchange::runThroughputBenchmark(orders);

        exchange::printThroughputResult(result, seed);

        const auto latencies = exchange::runLatencyBenchmark(orders);
        exchange::printLatencyResult(latencies);

        const auto statistics = 
        exchange::calculateLatencyStatistics(latencies);

        exchange::printLatencyStatistics(statistics);
    }
    catch (const std::exception& error)
    {
        cerr << "Benchmark failed: " << error.what() << '\n';
        return 1;
    }

    return 0;
}