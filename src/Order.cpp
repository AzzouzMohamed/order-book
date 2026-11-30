#include "Order.hpp"

#include <cctype>
#include <stdexcept>

Price parsePrice(const std::string& text) {
    // Split "10.50" into the integer part "10" and the decimal part "50".
    const std::size_t dot = text.find('.');
    const std::string units = text.substr(0, dot);
    const std::string cents = (dot == std::string::npos) ? "" : text.substr(dot + 1);

    auto allDigits = [](const std::string& s) {
        for (char c : s)
            if (!std::isdigit(static_cast<unsigned char>(c))) return false;
        return true;
    };
    if (units.empty() || units.size() > 12 || !allDigits(units) || !allDigits(cents) ||
        cents.size() > 2)
        throw std::invalid_argument("invalid price '" + text + "' (expected e.g. 10.50)");

    Price price = std::stoll(units) * 100;
    if (cents.size() == 1) price += (cents[0] - '0') * 10;   // "10.5" -> 1050
    if (cents.size() == 2) price += std::stoll(cents);       // "10.05" -> 1005
    if (price <= 0) throw std::invalid_argument("price must be positive");
    return price;
}

std::string formatPrice(Price price) {
    const Price cents = price % 100;
    return std::to_string(price / 100) + "." + (cents < 10 ? "0" : "") + std::to_string(cents);
}
