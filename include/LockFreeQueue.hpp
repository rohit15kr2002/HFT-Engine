#pragma once

#include <atomic>
#include <vector>
#include <optional>
#include <cassert>

template <typename T>
class LockFreeQueue {
public:
    explicit LockFreeQueue(size_t size) : buffer_(size), mask_(size - 1) {
        // Size must be a power of 2
        assert((size != 0) && ((size & (size - 1)) == 0));
        
        for (size_t i = 0; i < size; ++i) {
            buffer_[i].sequence.store(i, std::memory_order_relaxed);
        }
        head_.store(0, std::memory_order_relaxed);
        tail_.store(0, std::memory_order_relaxed);
    }

    bool push(const T& data) {
        Node* cell;
        size_t pos = tail_.load(std::memory_order_relaxed);
        
        while (true) {
            cell = &buffer_[pos & mask_];
            size_t seq = cell->sequence.load(std::memory_order_acquire);
            intptr_t dif = (intptr_t)seq - (intptr_t)pos;

            if (dif == 0) {
                if (tail_.compare_exchange_weak(pos, pos + 1, std::memory_order_relaxed)) {
                    break;
                }
            } else if (dif < 0) {
                return false; // Queue is full
            } else {
                pos = tail_.load(std::memory_order_relaxed);
            }
        }

        cell->data = data;
        cell->sequence.store(pos + 1, std::memory_order_release);
        return true;
    }

    bool pop(T& data) {
        Node* cell;
        size_t pos = head_.load(std::memory_order_relaxed);

        while (true) {
            cell = &buffer_[pos & mask_];
            size_t seq = cell->sequence.load(std::memory_order_acquire);
            intptr_t dif = (intptr_t)seq - (intptr_t)(pos + 1);

            if (dif == 0) {
                if (head_.compare_exchange_weak(pos, pos + 1, std::memory_order_relaxed)) {
                    break;
                }
            } else if (dif < 0) {
                return false; // Queue is empty
            } else {
                pos = head_.load(std::memory_order_relaxed);
            }
        }

        data = cell->data;
        cell->sequence.store(pos + mask_ + 1, std::memory_order_release);
        return true;
    }

private:
    struct Node {
        std::atomic<size_t> sequence;
        T data;
    };

    // Pad to avoid false sharing
    struct alignas(64) PaddedHead {
        std::atomic<size_t> head_;
    };
    struct alignas(64) PaddedTail {
        std::atomic<size_t> tail_;
    };

    std::vector<Node> buffer_;
    const size_t mask_;
    std::atomic<size_t> head_; // Using basic alignment for now, simpler
    std::atomic<size_t> tail_;
    // If we wanted true false-sharing avoidance we would wrap head/tail in padded structs
    // or use alignas on member variables if C++17/20 allowed it easily on members without warning quirks
};
