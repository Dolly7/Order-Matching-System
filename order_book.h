#pragma once

#include "order.h"

#include <list>
#include <map>
#include <unordered_map>
#include <functional>
#include <optional>

namespace matching {

// A single price level is a FIFO queue of resting orders (price-time priority).
using Level = std::list<Order>;

// Location record so cancel/modify is O(1) average instead of O(n) scan.
struct OrderLocation {
    Side side{};
    Price price{};
    Level::iterator it{};
};

// Bids are stored highest-price-first, asks lowest-price-first, so the
// "top of book" for either side is always begin() of the corresponding map.
class OrderBook {
public:
    // Returns best bid / best ask price, or std::nullopt if that side is empty.
    std::optional<Price> best_bid() const {
        if (bids_.empty()) return std::nullopt;
        return bids_.begin()->first;
    }

    std::optional<Price> best_ask() const {
        if (asks_.empty()) return std::nullopt;
        return asks_.begin()->first;
    }

    bool empty(Side side) const {
        return side == Side::Buy ? bids_.empty() : asks_.empty();
    }

    // Insert a resting order at the back of its price level's queue.
    void add_order(const Order& order) {
        if (order.side == Side::Buy) {
            auto& level = bids_[order.price];
            level.push_back(order);
            auto it = std::prev(level.end());
            locations_[order.id] = OrderLocation{order.side, order.price, it};
        } else {
            auto& level = asks_[order.price];
            level.push_back(order);
            auto it = std::prev(level.end());
            locations_[order.id] = OrderLocation{order.side, order.price, it};
        }
    }

    // Cancel an order by id. Returns true if it was found and removed.
    bool cancel_order(OrderId id) {
        auto loc_it = locations_.find(id);
        if (loc_it == locations_.end()) return false;

        const OrderLocation& loc = loc_it->second;
        if (loc.side == Side::Buy) {
            auto level_it = bids_.find(loc.price);
            if (level_it == bids_.end()) return false;
            level_it->second.erase(loc.it);
            if (level_it->second.empty()) bids_.erase(level_it);
        } else {
            auto level_it = asks_.find(loc.price);
            if (level_it == asks_.end()) return false;
            level_it->second.erase(loc.it);
            if (level_it->second.empty()) asks_.erase(level_it);
        }
        locations_.erase(loc_it);
        return true;
    }

    // Front-of-queue resting order on the given side (best price, oldest first), if any.
    Order* front(Side side) {
        if (side == Side::Buy) {
            if (bids_.empty()) return nullptr;
            auto& level = bids_.begin()->second;
            return level.empty() ? nullptr : &level.front();
        } else {
            if (asks_.empty()) return nullptr;
            auto& level = asks_.begin()->second;
            return level.empty() ? nullptr : &level.front();
        }
    }

    // Remove the current front order of the given side's best price level
    // (used after it has been fully filled).
    void pop_front(Side side) {
        if (side == Side::Buy) {
            if (bids_.empty()) return;
            auto level_it = bids_.begin();
            if (!level_it->second.empty()) {
                locations_.erase(level_it->second.front().id);
                level_it->second.pop_front();
            }
            if (level_it->second.empty()) bids_.erase(level_it);
        } else {
            if (asks_.empty()) return;
            auto level_it = asks_.begin();
            if (!level_it->second.empty()) {
                locations_.erase(level_it->second.front().id);
                level_it->second.pop_front();
            }
            if (level_it->second.empty()) asks_.erase(level_it);
        }
    }

    std::size_t order_count() const { return locations_.size(); }

    std::size_t bid_level_count() const { return bids_.size(); }
    std::size_t ask_level_count() const { return asks_.size(); }

private:
    // Highest price first for bids.
    std::map<Price, Level, std::greater<Price>> bids_;
    // Lowest price first for asks.
    std::map<Price, Level, std::less<Price>> asks_;

    std::unordered_map<OrderId, OrderLocation> locations_;
};

} // namespace matching
