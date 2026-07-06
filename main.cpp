#include "matching_engine.h"

#include <iostream>

using namespace matching;

static const char* side_str(Side s) { return s == Side::Buy ? "BUY" : "SELL"; }

int main() {
    MatchingEngine engine([](const Trade& t) {
        std::cout << "TRADE  resting=" << t.resting_order_id
                  << " incoming=" << t.incoming_order_id
                  << " price=" << t.price
                  << " qty=" << t.quantity << '\n';
    });

    OrderId next_id = 1;

    // Build up a small book.
    engine.submit(Order(next_id++, Side::Buy,  OrderType::Limit, 100, 10));
    engine.submit(Order(next_id++, Side::Buy,  OrderType::Limit,  99, 20));
    engine.submit(Order(next_id++, Side::Sell, OrderType::Limit, 102, 15));
    engine.submit(Order(next_id++, Side::Sell, OrderType::Limit, 103, 5));

    std::cout << "Best bid: " << engine.book().best_bid().value_or(-1) << '\n';
    std::cout << "Best ask: " << engine.book().best_ask().value_or(-1) << '\n';

    // Incoming aggressive buy crosses the book and should generate trades.
    std::cout << "\nSubmitting aggressive BUY 12 @ 103...\n";
    engine.submit(Order(next_id++, Side::Buy, OrderType::Limit, 103, 12));

    std::cout << "\nSubmitting MARKET SELL 8...\n";
    engine.submit(Order(next_id++, Side::Sell, OrderType::Market, 0, 8));

    std::cout << "\nFinal book: bid levels=" << engine.book().bid_level_count()
              << " ask levels=" << engine.book().ask_level_count()
              << " resting orders=" << engine.book().order_count() << '\n';

    return 0;
}
