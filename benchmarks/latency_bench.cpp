#include "OrderBook.h"
#include <algorithm>
#include <chrono>
#include <iostream>
#include <random>
#include <vector>

using Clock = std::chrono::steady_clock;

int main() {
    constexpr size_t kWarmup  = 10'000;
    constexpr size_t kSamples = 1'000'000;
    constexpr size_t kTotal   = kWarmup + kSamples;

    std::mt19937_64 rng(42);
    std::uniform_int_distribution<int64_t>  priceDist(95, 105);
    std::uniform_int_distribution<uint64_t> qtyDist(1, 100);
    std::bernoulli_distribution             isBuy(0.5);

    std::vector<Order> orders;
    orders.reserve(kTotal);
    for (uint64_t i = 1; i <= kTotal; ++i) {
        Order o{};
        o.id       = i;
        o.side     = isBuy(rng) ? Side::Buy : Side::Sell;
        o.type     = OrderType::Limit;
        o.price    = priceDist(rng);
        o.quantity = qtyDist(rng);
        o.sequence = i;
        orders.push_back(o);
    }


    OrderBook book;
    for (size_t i = 0; i < kWarmup; ++i) {
        book.addOrder(orders[i]);
    }

    std::vector<uint64_t> latencies;
    latencies.reserve(kSamples);
    for (size_t i = kWarmup; i < kTotal; ++i) {
        auto t0 = Clock::now();
        book.addOrder(orders[i]);
        auto t1 = Clock::now();
        latencies.push_back(
            std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count());
    }

    std::sort(latencies.begin(), latencies.end());

    auto pct = [&](double p) {
        return latencies[static_cast<size_t>(p * (latencies.size() - 1))];
    };

    std::cout << "samples: " << latencies.size() << "\n"
              << "p50:   " << pct(0.50)  << " ns\n"
              << "p90:   " << pct(0.90)  << " ns\n"
              << "p99:   " << pct(0.99)  << " ns\n"
              << "p99.9: " << pct(0.999) << " ns\n"
              << "max:   " << latencies.back() << " ns\n";

    std::vector<uint64_t> overhead;
    overhead.reserve(kSamples);
    for (size_t i = 0; i < kSamples; ++i) {
        auto t0 = Clock::now();
        auto t1 = Clock::now();
        overhead.push_back(
            std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count());
    }
    std::sort(overhead.begin(), overhead.end());
    std::cout << "\n-- clock only (no work) --\n"
              << "p50:   " << overhead[overhead.size() / 2] << " ns\n"
              << "p99:   " << overhead[static_cast<size_t>(0.99 * (overhead.size() - 1))] << " ns\n"
              << "max:   " << overhead.back() << " ns\n";

        std::cout << "\nresting orders at end: " << book.orderCount() << "\n";
}