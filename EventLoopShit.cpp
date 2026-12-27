#include "EventLoopShit.h"
#include <unistd.h>

std::optional<EventLoopShit> EventLoopShit::create(int& error) {
    const int epfd = epoll_create1(EPOLL_CLOEXEC);
    if (epfd == -1) {
        error = errno;
        return std::nullopt;
    }
    error = 0;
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

int EventLoopShit::ctl_add(const int fd, const uint32_t events, int& error) const {
    epoll_event ev{};
    ev.events = events;
    ev.data.fd = fd;
    const int status = epoll_ctl(epfd_, EPOLL_CTL_ADD, fd, &ev);
    if (status != 0) {
        error = errno;
        return status;
    }
    error = 0;
    return status;
}

int EventLoopShit::ctl_mod(const int fd, const uint32_t events, int& error) const {
    epoll_event ev{};
    ev.events = events;
    ev.data.fd = fd;
    const int status = epoll_ctl(epfd_, EPOLL_CTL_MOD, fd, &ev);
    if (status != 0) {
        error = errno;
        return status;
    }
    error = 0;
    return status;
}

int EventLoopShit::ctl_del(const int fd, int& error) const {
    const int status = epoll_ctl(epfd_, EPOLL_CTL_DEL, fd, nullptr);
    if (status != 0) {
        error = errno;
        return status;
    }
    error = 0;
    return status;
}

CANcer::SpanShit<epoll_event> EventLoopShit::wait(int& error, const int timeout) {
    const int ready = epoll_wait(epfd_, events_.data(), MAX_EVENTS, timeout);
    if (ready < 0) {
        error = errno;
        return {nullptr, 0};
    }
    error = 0;
    return {events_.data(), static_cast<std::size_t>(ready)};
}