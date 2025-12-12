#pragma once

#include <sys/epoll.h>
#include <unistd.h>
#include <vector>
#include <array>
#include <unordered_map>
#include <functional>
#include <stdexcept>
#include <cerrno>
#include <cstring>
#include <iostream>

class Poller {
public:
    using Callback = std::function<void(uint32_t)>;

    Poller() {
        epoll_fd_ = epoll_create1(0);
        if (epoll_fd_ == -1) {
            throw std::runtime_error("Failed to create epoll fd");
        }
    }

    ~Poller() {
        if (epoll_fd_ != -1) {
            close(epoll_fd_);
        }
    }

    void add(int fd, uint32_t events, Callback cb) {
        struct epoll_event event;
        event.events = events;
        event.data.fd = fd;
        if (epoll_ctl(epoll_fd_, EPOLL_CTL_ADD, fd, &event) == -1) {
             throw std::runtime_error(std::string("epoll_ctl add failed: ") + strerror(errno));
        }
        callbacks_[fd] = cb;
    }

    void poll(int timeout_ms = -1) {
        int n = epoll_wait(epoll_fd_, events_.data(), max_events_, timeout_ms);
        if (n == -1) {
            if (errno != EINTR) {
                std::cerr << "epoll_wait failed: " << strerror(errno) << std::endl;
            }
            return;
        }

        for (int i = 0; i < n; ++i) {
            int fd = events_[i].data.fd;
            auto it = callbacks_.find(fd);
            if (it != callbacks_.end()) {
                it->second(events_[i].events);
            }
        }
    }

private:
    int epoll_fd_;
    static const int max_events_ = 64;
    std::array<struct epoll_event, max_events_> events_;
    std::unordered_map<int, Callback> callbacks_;
};
