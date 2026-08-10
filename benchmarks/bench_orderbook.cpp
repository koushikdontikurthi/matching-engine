#include <benchmark/benchmark.h>
#include "OrderBook.h"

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
BENCHMARK(BM_AddOrder);
BENCHMARK(BM_PartialMatch);
BENCHMARK(BM_CancelOrder);

BENCHMARK_MAIN();