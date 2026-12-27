#pragma once

#include <array>
#include <optional>
#include <sys/epoll.h>
#include <cerrno>
#include <cstdint>
#include <cstddef>

#include "SpanShit.h"

class EventLoopShit {
public:
    static std::optional<EventLoopShit> create(int& error);

    ~EventLoopShit();
    EventLoopShit(const EventLoopShit& other) = delete;
    EventLoopShit& operator=(const EventLoopShit& other) = delete;
    EventLoopShit(EventLoopShit&& other) noexcept;
    EventLoopShit& operator=(EventLoopShit&& other) noexcept;

    [[nodiscard]] int ctl_add(int fd, uint32_t events, int& error) const;
    [[nodiscard]] int ctl_mod(int fd, uint32_t events, int& error) const;
    [[nodiscard]] int ctl_del(int fd, int& error) const;
    CANcer::SpanShit<epoll_event> wait(int& error, int timeout = -1);

private:
    explicit EventLoopShit(int epfd);
    constexpr static std::size_t MAX_EVENTS = 16;
    int epfd_;
    std::array<epoll_event, MAX_EVENTS> events_ {};
};