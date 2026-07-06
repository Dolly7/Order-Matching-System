#pragma once

#include "order.h"
#include "order_book.h"

#include <vector>
#include <functional>

namespace matching {

class MatchingEngine {
public:
    using TradeCallback = std::function<void(const Trade&)>;

    explicit MatchingEngine(TradeCallback on_trade = nullptr)
        : on_trade_(std::move(on_trade)) {}

    // Submits a new order. Matches it against the resting book first;
    // any unfilled remainder of a Limit order is added to the book.
    // Market orders that can't be fully filled are dropped (no resting market orders).
    std::vector<Trade> submit(Order order) {
        std::vector<Trade> trades;
        Side opposite = order.side == Side::Buy ? Side::Sell : Side::Buy;

        while (order.quantity > 0) {
            Order* resting = book_.front(opposite);
            if (resting == nullptr) break;

            if (!prices_cross(order, *resting)) break;

            Quantity fill_qty = std::min(order.quantity, resting->quantity);
            Price fill_price = resting->price; // resting order sets the trade price

            Trade trade{resting->id, order.id, fill_price, fill_qty, now_ns()};
            trades.push_back(trade);
            if (on_trade_) on_trade_(trade);

            order.quantity -= fill_qty;
            resting->quantity -= fill_qty;

            if (resting->quantity == 0) {
                book_.pop_front(opposite);
            }
        }

        if (order.quantity > 0 && order.type == OrderType::Limit) {
            book_.add_order(order);
        }

        return trades;
    }

    bool cancel(OrderId id) { return book_.cancel_order(id); }

    const OrderBook& book() const { return book_; }

private:
    static bool prices_cross(const Order& incoming, const Order& resting) {
        if (incoming.type == OrderType::Market) return true;
        if (incoming.side == Side::Buy) {
            return incoming.price >= resting.price;
        } else {
            return incoming.price <= resting.price;
        }
    }

    OrderBook book_;
    TradeCallback on_trade_;
};

} // namespace matching
