#include "OrderBook.hpp"

#include <algorithm>
#include <iomanip>
#include <sstream>
#include <stdexcept>

std::vector<Trade> OrderBook::addOrder(Side side, Price price, Quantity quantity) {
    if (price <= 0) throw std::invalid_argument("price must be positive");
    if (quantity <= 0) throw std::invalid_argument("quantity must be positive");

    Order incoming{nextId_++, side, price, quantity};
    std::vector<Trade> newTrades;

    // 1) Trade against the other side of the book.
    if (side == Side::Buy)
        match(incoming, asks_, newTrades);
    else
        match(incoming, bids_, newTrades);

    // 2) Whatever is left waits in the book, at the back of its price level (time priority).
    if (incoming.quantity > 0) {
        if (side == Side::Buy)
            bids_[price].push_back(incoming);
        else
            asks_[price].push_back(incoming);
    }

    trades_.insert(trades_.end(), newTrades.begin(), newTrades.end());
    return newTrades;
}

template <typename Levels>
void OrderBook::match(Order& incoming, Levels& oppositeSide, std::vector<Trade>& newTrades) {
    // Prices cross when the buyer pays at least what the seller asks.
    auto pricesCross = [&](Price restingPrice) {
        return incoming.side == Side::Buy ? restingPrice <= incoming.price
                                          : restingPrice >= incoming.price;
    };

    // begin() is always the best price of the opposite side.
    while (incoming.quantity > 0 && !oppositeSide.empty() &&
           pricesCross(oppositeSide.begin()->first)) {
        auto bestLevel = oppositeSide.begin();
        Queue& queue = bestLevel->second;
        Order& resting = queue.front();   // oldest order at this price

        const Quantity traded = std::min(incoming.quantity, resting.quantity);
        const bool incomingIsBuy = incoming.side == Side::Buy;
        newTrades.push_back(Trade{
            incomingIsBuy ? incoming.id : resting.id,
            incomingIsBuy ? resting.id : incoming.id,
            resting.price,   // the price of the order already in the book
            traded,
        });

        incoming.quantity -= traded;
        resting.quantity -= traded;

        if (resting.quantity == 0) queue.pop_front();        // fully filled: remove it
        if (queue.empty()) oppositeSide.erase(bestLevel);    // no order left at this price
    }
}

std::optional<Price> OrderBook::bestBid() const {
    if (bids_.empty()) return std::nullopt;
    return bids_.begin()->first;
}

std::optional<Price> OrderBook::bestAsk() const {
    if (asks_.empty()) return std::nullopt;
    return asks_.begin()->first;
}

namespace {

template <typename Levels>
Quantity totalAt(const Levels& levels, Price price) {
    const auto it = levels.find(price);
    if (it == levels.end()) return 0;
    Quantity total = 0;
    for (const Order& o : it->second) total += o.quantity;
    return total;
}

} // namespace

Quantity OrderBook::volumeAt(Side side, Price price) const {
    return side == Side::Buy ? totalAt(bids_, price) : totalAt(asks_, price);
}

std::size_t OrderBook::orderCount() const {
    std::size_t count = 0;
    for (const auto& [price, queue] : bids_) count += queue.size();
    for (const auto& [price, queue] : asks_) count += queue.size();
    return count;
}

std::string OrderBook::toString() const {
    std::ostringstream out;
    auto line = [&](const char* side, Price price, const Queue& queue) {
        Quantity total = 0;
        for (const Order& o : queue) total += o.quantity;
        out << "  " << side << "  " << std::setw(7) << formatPrice(price) << "  x " << total << "  ("
            << queue.size() << (queue.size() == 1 ? " order" : " orders") << ")\n";
    };

    // Asks from highest to lowest, so the best ask ends up just above the spread.
    for (auto it = asks_.rbegin(); it != asks_.rend(); ++it) line("SELL", it->first, it->second);
    out << "  ----------------------------\n";
    for (const auto& [price, queue] : bids_) line("BUY ", price, queue);
    return out.str();
}
