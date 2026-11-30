#include "OrderBook.hpp"

#include <gtest/gtest.h>

// Helper: prices in the tests are written in cents, e.g. 1050 = 10.50

// ---------- Prices ----------

TEST(Price, ParseAndFormat) {
    EXPECT_EQ(parsePrice("10.50"), 1050);
    EXPECT_EQ(parsePrice("10.5"), 1050);
    EXPECT_EQ(parsePrice("10.05"), 1005);
    EXPECT_EQ(parsePrice("10"), 1000);
    EXPECT_EQ(formatPrice(1050), "10.50");
    EXPECT_EQ(formatPrice(1005), "10.05");
    EXPECT_EQ(formatPrice(7), "0.07");
}

TEST(Price, RejectsInvalidInput) {
    EXPECT_THROW(parsePrice("abc"), std::invalid_argument);
    EXPECT_THROW(parsePrice("10.555"), std::invalid_argument);   // 3 decimals
    EXPECT_THROW(parsePrice("-5"), std::invalid_argument);
    EXPECT_THROW(parsePrice("0"), std::invalid_argument);
    EXPECT_THROW(parsePrice(""), std::invalid_argument);
}

// ---------- Orders that do not trade ----------

TEST(OrderBook, EmptyBook) {
    OrderBook book;
    EXPECT_FALSE(book.bestBid().has_value());
    EXPECT_FALSE(book.bestAsk().has_value());
    EXPECT_EQ(book.orderCount(), 0u);
}

TEST(OrderBook, OrdersThatDoNotCrossWaitInTheBook) {
    OrderBook book;
    EXPECT_TRUE(book.addOrder(Side::Buy, 1000, 100).empty());
    EXPECT_TRUE(book.addOrder(Side::Sell, 1010, 50).empty());   // 10.10 > 10.00: no trade

    EXPECT_EQ(book.bestBid(), 1000);
    EXPECT_EQ(book.bestAsk(), 1010);
    EXPECT_EQ(book.orderCount(), 2u);
}

TEST(OrderBook, BestPricesAreHighestBidAndLowestAsk) {
    OrderBook book;
    book.addOrder(Side::Buy, 990, 10);
    book.addOrder(Side::Buy, 1000, 10);
    book.addOrder(Side::Buy, 980, 10);
    book.addOrder(Side::Sell, 1030, 10);
    book.addOrder(Side::Sell, 1010, 10);
    book.addOrder(Side::Sell, 1020, 10);

    EXPECT_EQ(book.bestBid(), 1000);
    EXPECT_EQ(book.bestAsk(), 1010);
}

// ---------- Matching ----------

TEST(OrderBook, FullMatchRemovesBothOrders) {
    OrderBook book;
    book.addOrder(Side::Sell, 1000, 100);
    const auto trades = book.addOrder(Side::Buy, 1000, 100);

    ASSERT_EQ(trades.size(), 1u);
    EXPECT_EQ(trades[0].buyOrderId, 2u);
    EXPECT_EQ(trades[0].sellOrderId, 1u);
    EXPECT_EQ(trades[0].price, 1000);
    EXPECT_EQ(trades[0].quantity, 100);
    EXPECT_EQ(book.orderCount(), 0u);
}

TEST(OrderBook, PartialFillLeavesTheRestInTheBook) {
    OrderBook book;
    book.addOrder(Side::Sell, 1000, 30);
    const auto trades = book.addOrder(Side::Buy, 1000, 100);   // wants 100, only 30 available

    ASSERT_EQ(trades.size(), 1u);
    EXPECT_EQ(trades[0].quantity, 30);
    EXPECT_EQ(book.volumeAt(Side::Buy, 1000), 70);   // the remaining 70 wait in the book
    EXPECT_FALSE(book.bestAsk().has_value());
}

TEST(OrderBook, RestingOrderCanBePartiallyFilled) {
    OrderBook book;
    book.addOrder(Side::Buy, 1000, 100);
    book.addOrder(Side::Sell, 1000, 40);

    EXPECT_EQ(book.volumeAt(Side::Buy, 1000), 60);
    EXPECT_EQ(book.orderCount(), 1u);
}

TEST(OrderBook, TradeHappensAtTheRestingOrderPrice) {
    OrderBook book;
    book.addOrder(Side::Sell, 1000, 10);                       // seller asks 10.00
    const auto trades = book.addOrder(Side::Buy, 1050, 10);    // buyer would pay up to 10.50
    ASSERT_EQ(trades.size(), 1u);
    EXPECT_EQ(trades[0].price, 1000);                          // trades at 10.00
}

TEST(OrderBook, PricePriorityBestPriceTradesFirst) {
    OrderBook book;
    book.addOrder(Side::Sell, 1020, 10);   // id 1
    book.addOrder(Side::Sell, 1000, 10);   // id 2: cheapest
    book.addOrder(Side::Sell, 1010, 10);   // id 3

    const auto trades = book.addOrder(Side::Buy, 1020, 10);
    ASSERT_EQ(trades.size(), 1u);
    EXPECT_EQ(trades[0].sellOrderId, 2u);
    EXPECT_EQ(trades[0].price, 1000);
}

TEST(OrderBook, TimePrioritySamePriceFirstInFirstOut) {
    OrderBook book;
    book.addOrder(Side::Buy, 1000, 10);   // id 1: arrived first
    book.addOrder(Side::Buy, 1000, 10);   // id 2
    book.addOrder(Side::Buy, 1000, 10);   // id 3

    const auto trades = book.addOrder(Side::Sell, 1000, 15);
    ASSERT_EQ(trades.size(), 2u);
    EXPECT_EQ(trades[0].buyOrderId, 1u);
    EXPECT_EQ(trades[0].quantity, 10);
    EXPECT_EQ(trades[1].buyOrderId, 2u);
    EXPECT_EQ(trades[1].quantity, 5);
    EXPECT_EQ(book.volumeAt(Side::Buy, 1000), 15);   // 5 left on #2, 10 on #3
}

TEST(OrderBook, BigOrderSweepsSeveralPriceLevels) {
    OrderBook book;
    book.addOrder(Side::Sell, 1000, 10);
    book.addOrder(Side::Sell, 1010, 20);
    book.addOrder(Side::Sell, 1020, 30);
    book.addOrder(Side::Sell, 1030, 40);

    // Buy 50 up to 10.20: takes 10 @ 10.00, 20 @ 10.10, 20 of the 30 @ 10.20.
    const auto trades = book.addOrder(Side::Buy, 1020, 50);
    ASSERT_EQ(trades.size(), 3u);
    EXPECT_EQ(trades[0].price, 1000);
    EXPECT_EQ(trades[1].price, 1010);
    EXPECT_EQ(trades[2].price, 1020);
    EXPECT_EQ(trades[2].quantity, 20);

    EXPECT_EQ(book.bestAsk(), 1020);
    EXPECT_EQ(book.volumeAt(Side::Sell, 1020), 10);
    EXPECT_FALSE(book.bestBid().has_value());   // the buy order was fully filled
}

TEST(OrderBook, LimitPriceStopsTheSweep) {
    OrderBook book;
    book.addOrder(Side::Buy, 1000, 10);
    book.addOrder(Side::Buy, 990, 10);

    // Sell 30 at 9.95 minimum: trades with 10.00 only, then the rest waits at 9.95.
    const auto trades = book.addOrder(Side::Sell, 995, 30);
    ASSERT_EQ(trades.size(), 1u);
    EXPECT_EQ(book.bestAsk(), 995);
    EXPECT_EQ(book.volumeAt(Side::Sell, 995), 20);
    EXPECT_EQ(book.bestBid(), 990);   // 9.90 < 9.95: no trade
}

TEST(OrderBook, TradeHistoryKeepsEveryTrade) {
    OrderBook book;
    book.addOrder(Side::Sell, 1000, 10);
    book.addOrder(Side::Buy, 1000, 4);
    book.addOrder(Side::Buy, 1000, 6);
    ASSERT_EQ(book.trades().size(), 2u);
    EXPECT_EQ(book.trades()[0].quantity, 4);
    EXPECT_EQ(book.trades()[1].quantity, 6);
}

TEST(OrderBook, RejectsInvalidOrders) {
    OrderBook book;
    EXPECT_THROW(book.addOrder(Side::Buy, 1000, 0), std::invalid_argument);
    EXPECT_THROW(book.addOrder(Side::Buy, 1000, -5), std::invalid_argument);
    EXPECT_THROW(book.addOrder(Side::Sell, 0, 10), std::invalid_argument);
    EXPECT_EQ(book.orderCount(), 0u);
}

TEST(OrderBook, DisplayShowsAsksAboveBids) {
    OrderBook book;
    book.addOrder(Side::Buy, 1000, 100);
    book.addOrder(Side::Buy, 1000, 50);
    book.addOrder(Side::Sell, 1010, 30);
    EXPECT_EQ(book.toString(),
              "  SELL    10.10  x 30  (1 order)\n"
              "  ----------------------------\n"
              "  BUY     10.00  x 150  (2 orders)\n");
}
