#pragma once

#include "Types.hpp"
#include "LockFreeQueue.hpp"
#include "Strategy.hpp"
#include <vector>
#include <thread>
#include <atomic>
#include <iostream>

class WorkerPool {
public:
    WorkerPool(LockFreeQueue<Tick>& inputQueue, LockFreeQueue<Order>& outputQueue)
        : inputQueue_(inputQueue), outputQueue_(outputQueue), running_(false) {
    }

    ~WorkerPool() {
        stop();
    }

    void start(int numThreads) {
        if (running_) return; // Already running
        running_ = true;
        for (int i = 0; i < numThreads; ++i) {
            workers_.emplace_back([this]() {
                run();
            });
        }
    }

    void stop() {
        running_ = false;
        for (auto& t : workers_) {
            if (t.joinable()) t.join();
        }
        workers_.clear();
    }

private:
    void run() {
        // Each worker has its own strategy instance or shared?
        // Usually strategies are per-symbol or need synchronization.
        // For this demo, let's say each worker handles any tick and uses a stateless strategy 
        // OR a fresh instance. If stateful, we need sharding by symbol.
        // Let's assume stateless/simple for now, using a local strategy instance.
        
        auto strategy = StrategyFactory::createStrategy("MA", 150.0);

        while (running_) {
            Tick tick;
            if (inputQueue_.pop(tick)) {
                auto orderOpt = strategy->onTick(tick);
                if (orderOpt) {
                    // Risk check could go here
                    // ...
                    
                    // Push to order queue
                    while (!outputQueue_.push(*orderOpt) && running_) {
                        // Spin if full
                        std::this_thread::yield();
                    }
                }
            } else {
                // Queue empty, spin/yield
                std::this_thread::yield(); 
            }
        }
    }

    LockFreeQueue<Tick>& inputQueue_;
    LockFreeQueue<Order>& outputQueue_;
    std::vector<std::thread> workers_;
    std::atomic<bool> running_;
};
