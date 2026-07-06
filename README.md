# Order Matching Engine

A limit order book and matching engine in C++17, implementing price-time
priority matching with sub-microsecond order processing latency.

This is a systems-level project focused on data structure and latency
tradeoffs rather than a full exchange simulator — the goal is to show how
a matching engine is actually built, not just that it "works."

## What it does

- Accepts **limit** and **market** orders on both sides of the book
- Matches incoming orders against the resting book using **price-time
  priority** (best price first, then FIFO within a price level)
- Supports **O(1) average-case cancel** via an order-id lookup table
- Reports **trades** as they occur through a callback
- Includes a benchmark harness measuring **p50/p99/p99.9 latency**
  under randomized order flow

## Architecture

```
include/
  order.h            Order / Trade value types, Side / OrderType enums
  order_book.h        Price-level book: std::map<Price, FIFO queue> per side
  matching_engine.h    Matching logic: crosses incoming orders against the book
src/main.cpp           Small runnable demo of a few orders crossing
benchmark/benchmark.cpp Latency benchmark over randomized order flow
tests/test_matching_engine.cpp   Self-contained unit tests (no external deps)
```

### Order book design

Each side of the book is a `std::map<Price, std::list<Order>>`:

- The **map** keeps price levels sorted (bids descending, asks ascending),
  so the best price is always `begin()` — O(log n) insert/erase by price,
  O(1) access to top-of-book.
- Each price level is a **FIFO list**, giving correct time priority within
  a price level in O(1) push/pop at the ends.
- A separate `unordered_map<OrderId, OrderLocation>` stores an iterator
  into the exact list node for every resting order, so **cancel is O(1)
  average** instead of an O(n) scan across price levels — this is the
  detail that matters most for real matching engine performance and is
  the main reason a naive `vector<Order>` book falls over at scale.

### Matching logic

An incoming order walks the opposite side's book from best price outward:

1. If the incoming order's price crosses the resting best price (or it's a
   Market order), fill the minimum of the two quantities at the **resting
   order's price** (standard price-improvement-to-taker convention).
2. Fully-filled resting orders are popped off the book; partially filled
   orders keep their place in the queue.
3. Any unfilled remainder of a **Limit** order is added to the book. A
   **Market** order's unfilled remainder is dropped — it never rests.

### Why integer ticks for price

Prices are stored as `int64_t` ticks rather than `double`. Floating point
equality/ordering at price levels is a common source of subtle correctness
bugs in matching engines (e.g. `0.1 + 0.2 != 0.3`), so real systems
normalize prices to integer ticks before they ever reach the book.

## Building

Requires a C++17 compiler. Two ways to build:

**Direct (no dependencies):**
```bash
g++ -std=c++17 -O3 -Iinclude src/main.cpp -o demo
g++ -std=c++17 -O3 -Iinclude benchmark/benchmark.cpp -o benchmark
g++ -std=c++17 -O3 -Iinclude tests/test_matching_engine.cpp -o unit_tests
```

**CMake:**
```bash
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build .
```

## Running

```bash
./demo          # small worked example with printed trades
./unit_tests    # 25 correctness checks (book state, matching, priority, cancel)
./benchmark [N] # latency benchmark over N random orders (default 1,000,000)
```

## Benchmark results

Measured on the CI container (results will vary by machine; run it
yourself and drop your numbers in here):

```
Orders submitted: 1,000,000
Trades generated: 776,376

submit() latency, all orders:
  mean:  238.0 ns
  p50:   181.0 ns
  p99:   720.0 ns
  p99.9: 1710.0 ns
```

Sub-microsecond p99 latency for order submission (insert-or-match) at 1M
random orders, single-threaded, no lock-free structures — the map + FIFO
list design is enough to get into the hundreds-of-nanoseconds range before
any exotic optimization.

## Possible extensions

- Order modify (cancel-replace) as a single operation
- Multiple instruments / multiple books behind one engine
- Lock-free / intrusive data structures to push p99.9 down further
- A simple FIX-style text protocol for order entry over a socket
- Iceberg / hidden-quantity order support

## Design tradeoffs (worth mentioning in an interview)

- **`std::map` vs a flat array of price levels**: a map handles sparse,
  wide price ranges without wasting memory, at the cost of `log n`
  price-level lookup. A real venue with a known tick size and bounded
  price range would likely use a flat array indexed by price for O(1)
  level access — that's the natural next optimization here.
- **FIFO fairness vs pro-rata matching**: this engine implements strict
  price-time priority. Some real markets (options, some futures) use
  pro-rata allocation instead, which changes the level data structure
  requirements.
- **Single-threaded**: no locking is needed because there's one engine
  thread. A multi-threaded design would need either a single writer
  thread with a lock-free inbound queue, or sharding by instrument.
