#pragma once

#include <array>
#include <optional>
#include <sys/epoll.h>
#include <cstdint>
#include <cstddef>

#include "SpanShit.h"

class EventLoopShit {
public:
    static std::optional<EventLoopShit> create();

    ~EventLoopShit();
    EventLoopShit(const EventLoopShit& other) = delete;
    EventLoopShit& operator=(const EventLoopShit& other) = delete;
    EventLoopShit(EventLoopShit&& other) noexcept;
    EventLoopShit& operator=(EventLoopShit&& other) noexcept;

    [[nodiscard]] int ctl_add(int fd, uint32_t events) const;
    [[nodiscard]] int ctl_mod(int fd, uint32_t events) const;
    [[nodiscard]] int ctl_del(int fd) const;

    SpanShit<epoll_event> wait(int timeout = -1);
private:
    explicit EventLoopShit(int epfd);
    constexpr static std::size_t MAX_EVENTS = 16;
    int epfd_;
    std::array<epoll_event, MAX_EVENTS> events_ {};
};