#pragma once

#include "Types.hpp"
#include <thread>
#include <atomic>
#include <chrono>
#include <random>
#include <unistd.h>
#include <iostream>

class MarketDataSimulator {
public:
    MarketDataSimulator(int fd) : fd_(fd), running_(false) {}

    void start() {
        running_ = true;
        worker_ = std::thread([this]() {
            std::mt19937 gen(std::random_device{}());
            std::uniform_real_distribution<> priceDist(100.0, 200.0);
            std::uniform_real_distribution<> volDist(1.0, 100.0);
            std::uniform_int_distribution<> symDist(0, 2);
            std::vector<std::string> symbols = {"AAPL", "GOOG", "MSFT"};

            while (running_) {
                Tick tick;
                tick.timestamp = std::chrono::duration_cast<std::chrono::nanoseconds>(
                    std::chrono::system_clock::now().time_since_epoch()
                ).count();
                
                int symIdx = symDist(gen);
                tick.symbol.set(symbols[symIdx]);
                tick.price = priceDist(gen);
                tick.volume = volDist(gen);

                ssize_t sent = write(fd_, &tick, sizeof(Tick));
                if (sent != sizeof(Tick)) {
                    // Handle error or buffer full (in real scenario)
                    // For now, just yield
                }

                // Simulate some delay/jitter
                std::this_thread::sleep_for(std::chrono::microseconds(1)); 
            }
        });
    }

    void stop() {
        running_ = false;
        if (worker_.joinable()) {
            worker_.join();
        }
    }

private:
    int fd_;
    std::atomic<bool> running_;
    std::thread worker_;
};
