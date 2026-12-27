#include "CanSocketShit.h"

#include <sys/socket.h>
#include <net/if.h>
#include <linux/can.h>
#include <unistd.h>
#include <cerrno>

std::optional<CanSocketShit> CanSocketShit::create(int &error) {
    const int can_socket = socket(AF_CAN, SOCK_RAW | SOCK_NONBLOCK | SOCK_CLOEXEC, CAN_RAW);
    if (can_socket == -1) {
        error = errno;
        return std::nullopt;
    }
    error = 0;
    return CanSocketShit(can_socket);
}

CanSocketShit::CanSocketShit(const int socket_fd) : socket_fd_(socket_fd) {}

CanSocketShit::~CanSocketShit() {
    if (socket_fd_ >= 0) {
        close(socket_fd_);
    }
}

CanSocketShit::CanSocketShit(CanSocketShit &&other) noexcept : socket_fd_(other.socket_fd_) {
    other.socket_fd_ = -1;
}

CanSocketShit& CanSocketShit::operator=(CanSocketShit &&other) noexcept {
    if (this == &other) {
        return *this;
    }

    if (socket_fd_ >= 0) {
        close(socket_fd_);
    }

    socket_fd_ = other.socket_fd_;
    other.socket_fd_ = -1;

    return *this;
}

bool CanSocketShit::binding(const char* can_interface, int& error) const {
    if (can_interface == nullptr) {
        return false;
    }

    if (can_interface[0] == '\0') {
        return false;
    }

    sockaddr_can can_addr{};
    can_addr.can_family = AF_CAN;
    can_addr.can_ifindex = static_cast<int>(if_nametoindex(can_interface));

    if (can_addr.can_ifindex == 0) {
        error = errno;
        return false;
    }

    if (bind(socket_fd_, reinterpret_cast<sockaddr*>(&can_addr), sizeof(can_addr)) == -1) {
        error = errno;
        return false;
    }

    error = 0;
    return true;
}

ssize_t CanSocketShit::send_frame(const can_frame& frame, int& error) const {
    const ssize_t sent_bytes = write(socket_fd_, &frame, sizeof(frame));

    if (sent_bytes == -1) {
        error = errno;
        return sent_bytes;
    }

    error = 0;
    return sent_bytes;
}

ssize_t CanSocketShit::read_frame(can_frame &frame, int& error) const {
    const ssize_t read_bytes = read(socket_fd_, &frame, sizeof(frame));

    if (read_bytes == -1) {
        error = errno;
        return read_bytes;
    }

    error = 0;
    return read_bytes;
}

int CanSocketShit::get_socket_fd() const {
    return socket_fd_;
}

int CanSocketShit::get_socket_error() const {
    int error = 0;
    socklen_t len = sizeof(error);

    if (getsockopt(socket_fd_, SOL_SOCKET, SO_ERROR, &error, &len) < 0) {
        return errno;
    }

    return error;
}
