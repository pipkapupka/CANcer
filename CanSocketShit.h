#pragma once

#include <optional>
#include <sys/types.h>
#include <linux/can.h>

class CanSocketShit {
public:
    static std::optional<CanSocketShit> create(int& error);

    ~CanSocketShit();
    CanSocketShit(const CanSocketShit& other) = delete;
    CanSocketShit& operator=(const CanSocketShit& other) = delete;
    CanSocketShit(CanSocketShit&& other) noexcept;
    CanSocketShit& operator=(CanSocketShit&& other) noexcept;

    [[nodiscard]] bool binding(const char* can_interface, int& error) const;
    [[nodiscard]] ssize_t send_frame(const can_frame& frame, int& error) const;
    [[nodiscard]] ssize_t read_frame(can_frame& frame, int& error) const;

    [[nodiscard]] int get_socket_fd() const;
    [[nodiscard]] int get_socket_error() const;

private:
    explicit CanSocketShit(int socket_fd);
    int socket_fd_;
};
