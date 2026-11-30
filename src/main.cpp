// Command-line interface for the order book.
//
//   BUY 100 10.50      buy 100 units at 10.50 or less
//   SELL 50 10.60      sell 50 units at 10.60 or more
//   BOOK               show the order book
//   TRADES             show every trade
//   HELP / QUIT
#include "OrderBook.hpp"

#include <algorithm>
#include <cctype>
#include <iostream>
#include <sstream>
#include <string>

namespace {

void printTrade(const Trade& t) {
    std::cout << "  TRADE " << t.quantity << " @ " << formatPrice(t.price) << "  (buy #"
              << t.buyOrderId << ", sell #" << t.sellOrderId << ")\n";
}

void printHelp() {
    std::cout << "Commands:\n"
                 "  BUY <quantity> <price>    e.g. BUY 100 10.50\n"
                 "  SELL <quantity> <price>   e.g. SELL 50 10.60\n"
                 "  BOOK                      show the order book\n"
                 "  TRADES                    show all trades\n"
                 "  HELP, QUIT\n";
}

} // namespace

int main() {
    OrderBook book;
    std::cout << "Order book - type HELP for the commands.\n";

    std::string line;
    while (std::cout << "> " && std::getline(std::cin, line)) {
        std::istringstream in(line);
        std::string command;
        if (!(in >> command)) continue;   // empty line
        std::transform(command.begin(), command.end(), command.begin(),
                       [](unsigned char c) { return static_cast<char>(std::toupper(c)); });

        try {
            if (command == "BUY" || command == "SELL") {
                long long quantity = 0;
                std::string priceText;
                if (!(in >> quantity >> priceText))
                    throw std::invalid_argument("usage: " + command + " <quantity> <price>");

                const Side side = command == "BUY" ? Side::Buy : Side::Sell;
                const auto trades = book.addOrder(side, parsePrice(priceText), quantity);
                for (const Trade& t : trades) printTrade(t);
                if (trades.empty()) std::cout << "  No trade, order added to the book.\n";
            } else if (command == "BOOK") {
                std::cout << book.toString();
            } else if (command == "TRADES") {
                if (book.trades().empty()) std::cout << "  No trades yet.\n";
                for (const Trade& t : book.trades()) printTrade(t);
            } else if (command == "HELP") {
                printHelp();
            } else if (command == "QUIT" || command == "EXIT") {
                break;
            } else {
                std::cout << "  Unknown command '" << command << "' (type HELP)\n";
            }
        } catch (const std::exception& e) {
            std::cout << "  Error: " << e.what() << '\n';
        }
    }
    return 0;
}
