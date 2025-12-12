#pragma once

#include "Types.hpp"
#include <memory>
#include <vector>
#include <iostream>

// Abstract Base Class
class Strategy {
public:
    virtual ~Strategy() = default;
    virtual std::optional<Order> onTick(const Tick& tick) = 0;
};

// Simple Moving Average Strategy
class MovingAverageStrategy : public Strategy {
public:
    MovingAverageStrategy(double threshold) : threshold_(threshold) {}

    std::optional<Order> onTick(const Tick& tick) override {
        // Very simple logic: if price > threshold, SELL, else BUY
        // In reality, this would maintain state (SMA)
        Order order;
        order.timestamp = std::chrono::duration_cast<std::chrono::nanoseconds>(
            std::chrono::system_clock::now().time_since_epoch()
        ).count();
        // order.orderId generated later or here
        order.symbol = tick.symbol;
        order.quantity = 10;
        order.price = tick.price;

        if (tick.price > threshold_) {
            order.side = Side::SELL;
        } else {
            order.side = Side::BUY;
        }

        return order;
    }

private:
    double threshold_;
};

// Factory
class StrategyFactory {
public:
    static std::unique_ptr<Strategy> createStrategy(const std::string& type, double param) {
        if (type == "MA") {
            return std::make_unique<MovingAverageStrategy>(param);
        }
        return nullptr;
    }
};
