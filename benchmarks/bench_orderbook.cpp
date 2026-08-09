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

BENCHMARK(BM_AddOrder);
BENCHMARK_MAIN();