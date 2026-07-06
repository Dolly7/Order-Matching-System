#pragma once

#include <cstdint>
#include <chrono>

namespace matching {

using OrderId   = std::uint64_t;
using Price     = std::int64_t;   // price expressed in integer ticks to avoid float comparison issues
using Quantity  = std::int64_t;
using Timestamp = std::int64_t;   // nanoseconds since steady_clock epoch

enum class Side : std::uint8_t { Buy, Sell };
enum class OrderType : std::uint8_t { Limit, Market };

inline Timestamp now_ns() {
    return std::chrono::duration_cast<std::chrono::nanoseconds>(
               std::chrono::steady_clock::now().time_since_epoch())
        .count();
}

struct Order {
    OrderId id{};
    Side side{Side::Buy};
    OrderType type{OrderType::Limit};
    Price price{0};          // ignored for Market orders
    Quantity quantity{0};    // remaining quantity, mutated as fills occur
    Timestamp timestamp{0};  // used for price-time priority

    Order() = default;

    Order(OrderId id_, Side side_, OrderType type_, Price price_, Quantity qty_)
        : id(id_), side(side_), type(type_), price(price_), quantity(qty_),
          timestamp(now_ns()) {}
};

struct Trade {
    OrderId resting_order_id{};
    OrderId incoming_order_id{};
    Price price{0};
    Quantity quantity{0};
    Timestamp timestamp{0};
};

} // namespace matching
