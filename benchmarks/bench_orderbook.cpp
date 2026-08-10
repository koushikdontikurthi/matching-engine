#include <benchmark/benchmark.h>
#include "OrderBook.h"
#include "ReplayEngine.h"

static void BM_AddOrder(benchmark::State& state) {
    OrderBook book;
    uint64_t id =1;

    for (auto _ : state) {
        Order order;
        order.id = id++;
        order.side = Side::Buy;
        order.type = OrderType::Limit;
        order.price = 100;
        order.quantity = 10;
        order.sequence = id;
        book.addOrder(order);
    }
}

static void BM_PartialMatch(benchmark::State& state) {
    uint64_t id = 1;

    for(auto _ : state) {
        OrderBook book;

        Order sell;
        sell.id = id++;
        sell.side = Side::Sell;
        sell.type = OrderType::Limit;
        sell.price = 100; 
        sell.quantity = 10; 
        sell.sequence = id;
        book.addOrder(sell);

        Order buy;
        buy.id = id++;
        buy.side = Side::Buy;
        buy.type = OrderType::Limit;
        buy.price = 100;
        buy.quantity = 5; 
        buy.sequence = id;
        book.addOrder(buy);
    }
}

static void BM_CancelOrder(benchmark::State& state) {
    uint64_t id = 1;

    for (auto _ : state) {
        OrderBook book;

        Order order;
        order.id = id++;
        order.side = Side::Buy;
        order.type = OrderType::Limit;
        order.price = 100;
        order.quantity = 10;
        order.sequence = id;
        book.addOrder(order);
        book.cancelOrder(order.id);
        id++;
    }
}

static void BM_ReplayThroughput(benchmark::State& state) {
    // Build 10k events once outside the loop
    std::vector<Event> events;
    events.reserve(10000);

    for (uint64_t i = 1; i <= 10000; i++) {
        Order order;
        order.id = i;
        order.side = (i % 2 == 0) ? Side::Buy : Side::Sell;
        order.type = OrderType::Limit;
        order.price = 100 + (i % 10);
        order.quantity = 10;
        order.sequence = i;

        events.push_back({EventType::AddOrder, order, 0});
    }

    for (auto _ : state) {
        OrderBook book;
        ReplayEngine engine;
        engine.run(events, book);
    }

    state.SetItemsProcessed(state.iterations() * 10000);
}
BENCHMARK(BM_AddOrder);
BENCHMARK(BM_PartialMatch);
BENCHMARK(BM_CancelOrder);
BENCHMARK(BM_ReplayThroughput);

BENCHMARK_MAIN();