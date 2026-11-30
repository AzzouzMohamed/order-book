# Order Book (C++17)

![CI](https://github.com/AzzouzMohamed/order-book/actions/workflows/ci.yml/badge.svg)

A limit order book with **price-time priority** matching, the core component of a
trading venue. Buy and sell orders are matched automatically when their prices cross;
orders that cannot trade wait in the book.

## Example

```
> BUY 100 10.00
  No trade, order added to the book.
> BUY 80 9.95
  No trade, order added to the book.
> SELL 30 10.10
  No trade, order added to the book.
> SELL 60 10.20
  No trade, order added to the book.
> BOOK
  SELL    10.20  x 60  (1 order)
  SELL    10.10  x 30  (1 order)
  ----------------------------
  BUY     10.00  x 100  (1 order)
  BUY      9.95  x 80  (1 order)
> SELL 120 9.98
  TRADE 100 @ 10.00  (buy #1, sell #5)
> BOOK
  SELL    10.20  x 60  (1 order)
  SELL    10.10  x 30  (1 order)
  SELL     9.98  x 20  (1 order)
  ----------------------------
  BUY      9.95  x 80  (1 order)
```

The sell order for 120 at 9.98 minimum trades 100 with the buyer at 10.00. The buyer at
9.95 is below its limit, so the remaining 20 wait in the book at 9.98.

## Matching rules

1. **Price priority**: a new order trades first with the best price on the other side
   (lowest sell price for a buyer, highest buy price for a seller).
2. **Time priority**: at the same price, the oldest order trades first (FIFO).
3. **Trade price**: the price of the order that was already in the book.
4. **Partial fills**: an order can trade with several orders and several price levels.
   What is left waits in the book.

## Design

| Choice | Why |
|---|---|
| `std::map<Price, std::deque<Order>>` for each side | The map keeps prices sorted, so `begin()` is always the best price. Each price level is a FIFO queue. |
| Bids sorted with `std::greater`, asks with `std::less` | `begin()` gives the highest bid and the lowest ask with the same code |
| Prices as integer cents (`int64_t`) | `double` cannot represent 0.10 exactly; integers are exact |
| `match()` is a template | Bids and asks are maps with different comparators, so different types; one template avoids duplicating the matching loop |
| Logic in a library, CLI separate | The order book is tested without the user interface |

Complexity: adding an order costs O(log P) to find its price level (P = number of
price levels), plus O(1) per order it trades with.

## Build and run

Requirements: a C++17 compiler and CMake ≥ 3.16. GoogleTest is downloaded automatically.

```bash
cmake -S . -B build
cmake --build build
./build/order_book                  # interactive command line
ctest --test-dir build              # 16 unit tests
```

Commands: `BUY <quantity> <price>`, `SELL <quantity> <price>`, `BOOK`, `TRADES`, `HELP`, `QUIT`.

## Project structure

```
include/Order.hpp       Order, Trade, price helpers
include/OrderBook.hpp   OrderBook class
src/Order.cpp           price parsing and formatting
src/OrderBook.cpp       matching engine
src/main.cpp            command-line interface
tests/                  GoogleTest unit tests
```

## Roadmap

- [ ] Cancel an order by id
- [ ] Market orders (trade at any price)
- [ ] Load orders from a CSV file

## License

MIT, see [LICENSE](LICENSE).
