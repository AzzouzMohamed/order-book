#pragma once

#include "Order.hpp"

#include <deque>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <vector>

// A limit order book with price-time priority, like on a stock exchange.
//
// - Buy orders (bids) and sell orders (asks) that cannot trade wait in the book.
// - A new order first trades with the best orders on the other side, as long as
//   the prices cross. Whatever is left is added to the book.
// - Priority: best price first; at the same price, the oldest order first (FIFO).
// - A trade always happens at the price of the order that was already in the book.
class OrderBook {
public:
    // Adds a limit order, matches it, and returns the trades it produced
    // (empty if nothing traded). Throws std::invalid_argument if price or quantity <= 0.
    std::vector<Trade> addOrder(Side side, Price price, Quantity quantity);

    std::optional<Price> bestBid() const;   // highest buy price, if any
    std::optional<Price> bestAsk() const;   // lowest sell price, if any

    // Total quantity waiting at one price on one side (0 if none).
    Quantity volumeAt(Side side, Price price) const;

    // Number of orders waiting in the book.
    std::size_t orderCount() const;

    // All trades since the start, oldest first.
    const std::vector<Trade>& trades() const { return trades_; }

    // Text view of the book: asks on top (highest first), then bids.
    std::string toString() const;

private:
    // Orders waiting at one price, oldest first.
    using Queue = std::deque<Order>;

    // Matches `incoming` against one side of the book. Templated because bids and
    // asks are maps with different sort orders (so they have different types).
    template <typename Levels>
    void match(Order& incoming, Levels& oppositeSide, std::vector<Trade>& newTrades);

    // std::map keeps prices sorted, so begin() is always the best price:
    // - bids sorted from highest to lowest (std::greater)
    // - asks sorted from lowest to highest (default std::less)
    std::map<Price, Queue, std::greater<Price>> bids_;
    std::map<Price, Queue> asks_;

    std::vector<Trade> trades_;
    OrderId nextId_ = 1;
};
