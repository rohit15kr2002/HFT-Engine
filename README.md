# High-Performance Trading Pipeline

This project implements an end-to-end trading system pipeline in C++ optimized for low latency and high throughput. It simulates market data ingestion, strategy execution, and order generation using lock-free data structures and non-blocking I/O.

## Architecture & Flow

The system follows a producer-consumer architecture with a Reactor pattern for I/O:

1.  **Market Data Simulator (Producer)**:
    - Runs in a separate thread.
    - Generates synthetic `Tick` data (Symbol, Price, Volume).
    - Writes ticks to a UNIX socket (`socketpair`) using `SOCK_SEQPACKET` to simulate a network feed.

2.  **Network Ingestion (Reactor)**:
    - The main thread uses `epoll` (via `Poller` class) to monitor the read-end of the socket.
    - Upon receiving data, it reads `Tick` structs and pushes them into a **Lock-Free Ring Buffer** (Input Queue).
    - This creates a bridge between the network I/O and the processing threads.

3.  **Strategy Execution (Worker Pool)**:
    - A pool of worker threads (default 4) continuously spins/polls the Input Queue.
    - When a `Tick` is consumed, it is passed to a `Strategy` (e.g., `MovingAverageStrategy`).
    - The strategy decides whether to generate an `Order`.
    - Generated `Order` objects are pushed to a second **Lock-Free Ring Buffer** (Output Queue).

4.  **Order Gateway (Consumer)**:
    - A dedicated thread consumes `Order` objects from the Output Queue.
    - It simulates sending orders to an exchange and calculates latency metrics.

## Dependencies

To build and run this project, you need a Linux environment with the following installed:

*   **C++ Compiler**: GCC (g++) 10+ or Clang supporting **C++20**.
    *   Required for `std::atomic`, `std::thread`, and modern C++ features.
*   **CMake**: Version 3.10 or higher.
*   **Make**: Build automation tool.
*   **Pthreads**: POSIX Threads library (usually standard on Linux).

## Build Instructions

1.  Create a build directory:
    ```bash
    mkdir build
    cd build
    ```

2.  Run CMake:
    ```bash
    cmake ..
    ```

3.  Compile:
    ```bash
    make
    ```

## Running the System

Execute the binary from the build directory:

```bash
./trading_pipeline
```

The system will output throughput (ticks/sec, orders/sec) and average latency metrics every second.
Press `Ctrl+C` to stop.

## Key Technologies

*   **Lock-Free Queues**: Custom MPMC bounded queue using `std::atomic` sequence numbers to avoid mutex contention.
*   **epoll**: Linux-specific scalable I/O event notification mechanism.
*   **socketpair**: fast Inter-process/Inter-thread communication to simulate network sockets.
*   **Thread Pool**: Dedicated workers for parallel strategy evaluation.
