# Matching Engine

[![CI](https://github.com/koushikdontikurthi/matching-engine/actions/workflows/ci.yml/badge.svg)](https://github.com/koushikdontikurthi/matching-engine/actions/workflows/ci.yml)

A limit order book and matching engine I wrote in C++17 to learn how exchanges actually match orders, and how to measure latency honestly.

On my laptop it handles an incoming order in about **57 ns at the median and 250 ns at p99**, measured over a million randomized orders. How I measured that, and the 10 ms spike I had to track down first, are further down.

## What it does

You send it orders, and it matches them the way an exchange would:

- **Limit orders** trade at their price or better. Whatever doesn't fill sits in the book and waits.
- **Market orders** trade at whatever price is available until they're filled or the book runs dry. They never sit in the book.
- **Price-time priority**: the best price goes first, and at the same price, whoever arrived first goes first.
- **Cancels** by order ID.

There's also a small replay engine that feeds a recorded list of adds and cancels through the book. I use it for tests and throughput benchmarks.

## How it's built

The book is two sorted maps, one for bids and one for asks, keyed by price. Bids are sorted high-to-low and asks low-to-high, so the best price on either side is always the first element. Each price holds a `std::deque` of orders, so matching takes from the front and new orders join at the back, which gives FIFO for free.

To cancel quickly, there's an `unordered_map` from order ID to the order's side and price. A cancel looks up the price level directly instead of searching the whole book, then scans that one level for the order.

Prices are integers (ticks), not doubles, so there are no floating-point comparison surprises.

## Running it

You need CMake 3.14+ and a C++17 compiler. CMake downloads GoogleTest on its own.

```bash
cmake -S . -B build
cmake --build build -j
ctest --test-dir build --output-on-failure
```

To run the latency benchmark:

```bash
./build/latency_bench
```

To run the tests under AddressSanitizer and UBSan (what CI does):

```bash
cmake -S . -B build-asan -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer"
cmake --build build-asan -j
ctest --test-dir build-asan --output-on-failure
```

If Google Benchmark is installed, CMake also builds a few microbenchmarks in `benchmarks/bench_orderbook.cpp`. If it isn't, it just skips them.

## Tests

There are 11 GoogleTest cases: full fills, partial fills, orders that don't cross, cancels, time priority at the same price, replay, market buys and sells, market orders on an empty book, and two regression tests for a leak I found (more on that below).

GitHub Actions runs them on every push, once in a normal Release build and once with ASan + UBSan.

One thing I learned the hard way: my original tests used `assert()`, and CMake was set to Release, which defines `NDEBUG`, which deletes every `assert`. For a while the test binary printed "All tests passed!" while checking nothing. Moving to GoogleTest fixed that, and I now break a test on purpose whenever I set up something new, just to see it fail.

## Performance

### How I measure

`benchmarks/latency_bench.cpp` generates a million limit orders ahead of time from a fixed seed, with random side, prices between 95 and 105, and quantities between 1 and 100. The prices overlap, so a lot of orders match as soon as they arrive. It runs 10,000 orders first as a warmup, then times every single `addOrder` call on its own, sorts the results, and prints percentiles.

I wrote this instead of using only Google Benchmark because Google Benchmark reports averages, and the average hides exactly the slow calls I care about.

It also times an empty loop that just reads the clock twice. That tells me two things: reading the clock costs about 14 ns (which is included in every number below), and how long my machine randomly pauses the program when nothing is running.

### Numbers

Release build, WSL2 on my laptop, three runs each:

| | p50 | p90 | p99 | p99.9 | max |
|---|---|---|---|---|---|
| Now | 56–58 ns | 99–110 ns | 220–265 ns | 1.3–1.5 µs | 0.17–0.30 ms |
| Before the fix below | 72–74 ns | 195–224 ns | 441–521 ns | 1.5–2.0 µs | ~10 ms |
| Clock only | 14 ns | 18–43 ns | | | 30–280 µs |

Since the clock-only loop alone can stall for up to ~0.3 ms on WSL2, I don't read much into the max column. The p50 and p99 are the numbers I trust.

### The 10 ms spike

My first runs had a worst case of about 10 ms, over 100,000 times the median. Here's how I tracked it down.

First, I logged which order was the slowest. It was order #879,661 on every run. With a fixed seed, a spike in the same place every time comes from the code, not from Windows interrupting me.

My guess was the `unordered_map` index rehashing. The benchmark never cancels anything, so by the end there are 183,369 orders resting in the book, and every time the index outgrows its table it has to move every entry into a bigger one. At that size, one move takes milliseconds.

I tested it by reserving room for a million entries up front. The max dropped from about 10 ms to about 0.2 ms, and p99 roughly halved too, probably because a table with more empty space has fewer collisions on every insert and erase.

I actually got this wrong the first time. My first experiment showed no difference, and I almost dropped the idea. It turned out I had an uncommitted local edit that had already changed the reserve size, so I was comparing two versions that were almost the same. Now I run `git diff` before every experiment.

### The leak

While looking at the index, I found a real bug. When a resting order was completely filled, it got removed from its price level but never from the index, so the index grew forever. I wrote a failing test first, then fixed it.

The fix also taught me something. I first removed the order from the index *after* popping it off the deque. All the tests passed in the normal build. AddressSanitizer flagged it as a use-after-free: once the deque frees a block of memory, the reference I was reading from points at freed memory. It "worked" only because the old value happened to still be there. The fix is to read the ID first, then pop.

## What's missing

- **No trade reports.** Fills update quantities, but nothing reports which orders traded with which.
- **Cancel scans the price level**, which is O(k) for k orders at that price. Storing an iterator in the index and using a list would make it O(1).
- **Every insert allocates memory**, since `std::map`, `std::deque` and `std::unordered_map` all allocate per node. I think that's most of the remaining 0.2 ms tail. A memory pool allocated at startup would be the next step.
- **The index is sized for 1M resting orders.** Past that, the rehash spike comes back.
- **The benchmark has no cancels**, so the book keeps growing. Real order flow is mostly cancels and keeps books much smaller. Adding a realistic add/cancel mix is next on my list.
- **One thread**, no networking, no market data feed.
- **Measured on WSL2**, not a tuned Linux box with an isolated core.