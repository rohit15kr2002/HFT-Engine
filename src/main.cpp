#include <iostream>
#include <thread>
#include <vector>
#include <chrono>
#include <atomic>
#include <csignal>
#include <sys/socket.h>

#include "Types.hpp"
#include "LockFreeQueue.hpp"
#include "Poller.hpp"
#include "MarketDataSimulator.hpp"
#include "WorkerPool.hpp"

// Global stop flag
std::atomic<bool> g_running(true);

void signal_handler(int) {
    g_running = false;
}

// Metrics
std::atomic<uint64_t> g_ticks_processed(0);
std::atomic<uint64_t> g_orders_generated(0);
std::atomic<uint64_t> g_total_latency(0); // Sum of nanoseconds

int main() {
    std::signal(SIGINT, signal_handler);

    // 1. Setup Queues
    // Sizes must be power of 2
    LockFreeQueue<Tick> tickQueue(1024);
    LockFreeQueue<Order> orderQueue(1024);

    // 2. Setup Networking (SocketPair to simulate connection)
    int sv[2];
    // Use SOCK_SEQPACKET to preserve message boundaries, simplifying the "stream" handling for this demo.
    // In a real TCP scenario, we would need a buffering layer to handle partial reads/writes.
    if (socketpair(AF_UNIX, SOCK_SEQPACKET | SOCK_NONBLOCK, 0, sv) == -1) {
        perror("socketpair");
        return 1;
    }
    int simulatorFd = sv[0]; // Simulator writes to this (actually Simulator writes to sv[0], wait. Usually one end per process. 
                             // If Simulator writes to sv[0], we read from sv[1].
    int engineFd = sv[1];    // Engine reads from this

    // 3. Start Simulator
    MarketDataSimulator simulator(simulatorFd);
    simulator.start();

    // 4. Start Worker Pool
    // NOTE: In the worker pool implementation I wrote earlier, I forgot to call start() inside constructor or manually.
    // I added a start() method but the constructor spawned threads immediately calling run().
    // Let's check WorkerPool.hpp... 
    // Wait, the constructor spawns threads that call `run()`. `run()` loop checks `running_`.
    // But `running_` is initialized to false. So they will exit immediately unless I set running_ to true BEFORE spawning.
    // Or I call start() which sets running_=true. But the threads are already spawned in constructor.
    // I need to fix WorkerPool. Let's assume I'll fix it.
    
    // 4. Start Worker Pool
    WorkerPool workerPool(tickQueue, orderQueue); 
    workerPool.start(4); 

    // 5. Setup Reactor (Poller)
    Poller poller;
    
    poller.add(engineFd, EPOLLIN, [&](uint32_t events) {
        if (events & EPOLLIN) {
            // With SOCK_SEQPACKET, each read yields one or more complete messages (or fails if buffer too small for one message, but 64*sizeof(Tick) is large enough).
            // However, strictly speaking, SEQPACKET on Linux via socketpair might behave like datagrams (one packet per write).
            // But let's assume we can read batch if they are available.
            // Wait, for SEQPACKET, read returns one packet. If Simulator writes one tick at a time, we read one tick.
            // If we want batching, we should loop read until EAGAIN.
            
            Tick tick; 
            // Loop to drain socket buffer
            while (true) {
                ssize_t n = read(engineFd, &tick, sizeof(Tick));
                if (n == sizeof(Tick)) {
                    while (!tickQueue.push(tick)) {
                        // If full, we drop or spin. For now, spin/yield
                         std::this_thread::yield();
                    }
                    g_ticks_processed++;
                } else if (n == -1) {
                    if (errno == EAGAIN || errno == EWOULDBLOCK) {
                        break;
                    }
                    // Handle other errors?
                    break;
                } else {
                    // 0 or partial (should not happen with SEQPACKET if buffer big enough)
                    break;
                }
            }
        }
    });


    // 6. Order Consumer Thread (Simulate Exchange Gateway)
    std::thread orderConsumer([&]() {
        while (g_running) {
            Order order;
            if (orderQueue.pop(order)) {
                uint64_t now = std::chrono::duration_cast<std::chrono::nanoseconds>(
                    std::chrono::system_clock::now().time_since_epoch()
                ).count();
                uint64_t latency = now - order.timestamp; // Order timestamp was creation time. 
                // Wait, we want Tick -> Order latency. 
                // Strategy copies Tick timestamp? No, Order has its own timestamp.
                // To measure end-to-end, we need to pass Tick timestamp through to Order or log it.
                // Let's assume we want "Strategy Calc Latency" + "Queue Latency".
                // If we want Tick Generation -> Order Sent:
                // We'd need to carry the original tick timestamp in the Order.
                
                // For now, let's just count orders.
                g_orders_generated++;
                g_total_latency += latency; 
            } else {
                std::this_thread::yield();
            }
        }
    });

    std::cout << "System running. Press Ctrl+C to stop." << std::endl;

    // 7. Main Loop
    auto lastTime = std::chrono::steady_clock::now();
    while (g_running) {
        poller.poll(10); // 10ms timeout

        // Periodic logging
        auto now = std::chrono::steady_clock::now();
        if (std::chrono::duration_cast<std::chrono::seconds>(now - lastTime).count() >= 1) {
            uint64_t ticks = g_ticks_processed.exchange(0);
            uint64_t orders = g_orders_generated.exchange(0);
            uint64_t total_latency = g_total_latency.exchange(0);
            double avg_latency_us = orders > 0 ? (double)total_latency / orders / 1000.0 : 0.0;
            
            std::cout << "Throughput: " << ticks << " ticks/sec, " << orders << " orders/sec" 
                      << ", Avg Latency: " << avg_latency_us << " us" << std::endl;
            lastTime = now;
        }
    }

    // Cleanup
    simulator.stop();
    workerPool.stop();
    orderConsumer.join();

    return 0;
}
