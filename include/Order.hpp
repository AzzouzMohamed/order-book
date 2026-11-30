#pragma once

#include <cstdint>
#include <string>

// Prices are stored as an integer number of cents (10.50 -> 1050).
// Floating-point numbers cannot represent 0.10 exactly, so comparing or adding
// prices stored as double can give wrong results. Integers are always exact.
using Price = std::int64_t;
using Quantity = std::int64_t;
using OrderId = std::uint64_t;

enum class Side { Buy, Sell };

// A limit order: "buy (or sell) `quantity` units at `price` or better".
struct Order {
    OrderId id;
    Side side;
    Price price;
    Quantity quantity;   // remaining quantity, decreases when the order is (partially) filled
};

// A trade happens when a buy order and a sell order match.
struct Trade {
    OrderId buyOrderId;
    OrderId sellOrderId;
    Price price;
    Quantity quantity;
};

// "10.50" -> 1050. Throws std::invalid_argument on bad input (letters, 3 decimals, <= 0).
Price parsePrice(const std::string& text);

// 1050 -> "10.50"
std::string formatPrice(Price price);
