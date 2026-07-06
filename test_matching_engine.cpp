// Lightweight self-contained test harness — no external dependency (Catch2/GTest)
// required, so the project builds anywhere with just a C++17 compiler.

#include "matching_engine.h"

#include <cstdlib>
#include <iostream>
#include <string>

using namespace matching;

static int g_failures = 0;
static int g_checks = 0;

#define CHECK(cond)                                                          \
    do {                                                                     \
        ++g_checks;                                                         \
        if (!(cond)) {                                                      \
            ++g_failures;                                                   \
            std::cerr << "FAIL: " << #cond << "  (" << __FILE__ << ":"      \
                      << __LINE__ << ")\n";                                 \
        }                                                                    \
    } while (0)

static void test_add_and_top_of_book() {
    OrderBook book;
    book.add_order(Order(1, Side::Buy, OrderType::Limit, 100, 10));
    book.add_order(Order(2, Side::Buy, OrderType::Limit, 105, 5));
    book.add_order(Order(3, Side::Sell, OrderType::Limit, 110, 8));

    CHECK(book.best_bid().value() == 105); // highest bid wins
    CHECK(book.best_ask().value() == 110);
    CHECK(book.order_count() == 3);
}

static void test_cancel_order() {
    OrderBook book;
    book.add_order(Order(1, Side::Buy, OrderType::Limit, 100, 10));
    CHECK(book.cancel_order(1) == true);
    CHECK(book.cancel_order(1) == false); // already gone
    CHECK(book.empty(Side::Buy) == true);
}

static void test_simple_full_fill() {
    MatchingEngine engine;
    engine.submit(Order(1, Side::Sell, OrderType::Limit, 100, 10));
    auto trades = engine.submit(Order(2, Side::Buy, OrderType::Limit, 100, 10));

    CHECK(trades.size() == 1);
    CHECK(trades[0].price == 100);
    CHECK(trades[0].quantity == 10);
    CHECK(engine.book().order_count() == 0); // both fully filled
}

static void test_partial_fill_leaves_remainder_on_book() {
    MatchingEngine engine;
    engine.submit(Order(1, Side::Sell, OrderType::Limit, 100, 10));
    auto trades = engine.submit(Order(2, Side::Buy, OrderType::Limit, 100, 4));

    CHECK(trades.size() == 1);
    CHECK(trades[0].quantity == 4);
    CHECK(engine.book().order_count() == 1); // 6 left resting on the sell side
    CHECK(engine.book().best_ask().value() == 100);
}

static void test_price_time_priority() {
    MatchingEngine engine;
    // Two sell orders at the same price; first one in should be filled first.
    engine.submit(Order(1, Side::Sell, OrderType::Limit, 100, 5));
    engine.submit(Order(2, Side::Sell, OrderType::Limit, 100, 5));

    auto trades = engine.submit(Order(3, Side::Buy, OrderType::Limit, 100, 5));
    CHECK(trades.size() == 1);
    CHECK(trades[0].resting_order_id == 1); // FIFO: order 1 was resting first
}

static void test_price_crossing_multiple_levels() {
    MatchingEngine engine;
    engine.submit(Order(1, Side::Sell, OrderType::Limit, 100, 5));
    engine.submit(Order(2, Side::Sell, OrderType::Limit, 101, 5));

    // Aggressive buy at 101 should sweep both levels.
    auto trades = engine.submit(Order(3, Side::Buy, OrderType::Limit, 101, 10));
    CHECK(trades.size() == 2);
    CHECK(trades[0].price == 100);
    CHECK(trades[1].price == 101);
    CHECK(engine.book().order_count() == 0);
}

static void test_no_cross_rests_on_book() {
    MatchingEngine engine;
    engine.submit(Order(1, Side::Sell, OrderType::Limit, 110, 5));
    auto trades = engine.submit(Order(2, Side::Buy, OrderType::Limit, 100, 5));

    CHECK(trades.empty());
    CHECK(engine.book().order_count() == 2);
}

static void test_market_order_consumes_book_without_resting() {
    MatchingEngine engine;
    engine.submit(Order(1, Side::Sell, OrderType::Limit, 100, 5));

    // Market buy for more than is available: fills what it can, does not rest.
    auto trades = engine.submit(Order(2, Side::Buy, OrderType::Market, 0, 20));
    CHECK(trades.size() == 1);
    CHECK(trades[0].quantity == 5);
    CHECK(engine.book().order_count() == 0); // unfilled market remainder is dropped, not resting
}

int main() {
    test_add_and_top_of_book();
    test_cancel_order();
    test_simple_full_fill();
    test_partial_fill_leaves_remainder_on_book();
    test_price_time_priority();
    test_price_crossing_multiple_levels();
    test_no_cross_rests_on_book();
    test_market_order_consumes_book_without_resting();

    std::cout << (g_checks - g_failures) << "/" << g_checks << " checks passed\n";
    if (g_failures > 0) {
        std::cout << g_failures << " FAILURES\n";
        return 1;
    }
    std::cout << "All tests passed.\n";
    return 0;
}
