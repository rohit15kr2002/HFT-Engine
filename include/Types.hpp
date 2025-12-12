#pragma once

#include <cstdint>
#include <string>
#include <array>

// Use fixed size char array for symbol to avoid heap allocation
struct Symbol {
    std::array<char, 8> name;

    void set(const std::string& s) {
        size_t len = std::min(s.size(), name.size());
        for (size_t i = 0; i < len; ++i) name[i] = s[i];
        for (size_t i = len; i < name.size(); ++i) name[i] = '\0';
    }

    std::string toString() const {
        return std::string(name.data());
    }
};

struct Tick {
    uint64_t timestamp; // Nanoseconds
    Symbol symbol;
    double price;
    double volume;
};

enum class Side {
    BUY,
    SELL
};

struct Order {
    uint64_t timestamp; // Creation time
    uint64_t orderId;
    Symbol symbol;
    Side side;
    double price;
    double quantity;
};
