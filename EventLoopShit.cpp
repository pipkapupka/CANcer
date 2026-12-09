#include "EventLoopShit.h"
#include <unistd.h>

std::optional<EventLoopShit> EventLoopShit::create() {
    const int epfd = epoll_create1(0);
    if (epfd == -1)
        return std::nullopt;
    return EventLoopShit(epfd);
}

EventLoopShit::EventLoopShit(const int epfd) : epfd_(epfd) {}

EventLoopShit::~EventLoopShit() {
    if (epfd_ >= 0) {
        close(epfd_);
    }
}

EventLoopShit::EventLoopShit(EventLoopShit&& other) noexcept : epfd_(other.epfd_) {
    other.epfd_ = -1;
}

EventLoopShit& EventLoopShit::operator=(EventLoopShit&& other) noexcept {
    if (this == &other) {
        return *this;
    }

    if (epfd_ >= 0) {
        close(epfd_);
    }

    epfd_ = other.epfd_;
    other.epfd_ = -1;

    return *this;
}

int EventLoopShit::ctl_add(const int fd, const uint32_t events) const {
    epoll_event ev{};
    ev.events = events;
    ev.data.fd = fd;
    return epoll_ctl(epfd_, EPOLL_CTL_ADD, fd, &ev);
}

int EventLoopShit::ctl_mod(const int fd, const uint32_t events) const {
    epoll_event ev{};
    ev.events = events;
    ev.data.fd = fd;
    return epoll_ctl(epfd_, EPOLL_CTL_MOD, fd, &ev);
}

int EventLoopShit::ctl_del(const int fd) const {
    return epoll_ctl(epfd_, EPOLL_CTL_DEL, fd, nullptr);
}

SpanShit<epoll_event> EventLoopShit::wait(const int timeout) {
    const int ready = epoll_wait(epfd_, events_.data(), MAX_EVENTS, timeout);
    if (ready <= 0) {
        return {nullptr, 0};
    }
    return SpanShit(events_.data(), static_cast<std::size_t>(ready));
}