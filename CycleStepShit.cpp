#include "CycleStepShit.h"

#include <iostream>

std::optional<CycleStepShit> CycleStepShit::create(int &error) {
    // 1. can socket setup
    auto can_socket = CanSocketShit::create(error);
    if (!can_socket.has_value()) {
        return std::nullopt;
    }

    if (!can_socket.value().binding("vcan0", error)) {
        return std::nullopt;
    }

    // 2. epoll handler setup
    auto event_loop = EventLoopShit::create(error);
    if (!event_loop.has_value()) {
        return std::nullopt;
    }

    if (event_loop.value().ctl_add(can_socket.value().get_socket_fd(), EPOLLET | EPOLLIN | EPOLLOUT, error) != 0) {
        return std::nullopt;
    }

    // 3. fake buffers setup
    std::deque<can_frame> rx_buf{};
    std::deque<can_frame> tx_buf{};
    for (size_t i = 0; i < 10000; ++i) {
        can_frame frame_to_send = {
            255,
            {8},
            0,0,0,
            {'B', 'E', 'E', 'F', 'D', 'E', 'A', 'D'}
        };
        tx_buf.push_back(frame_to_send);
    }

    // 4. construct cycle step object
    return CycleStepShit(std::move(can_socket.value()), std::move(event_loop.value()), std::move(rx_buf), std::move(tx_buf));
}

CycleStepShit::CycleStepShit(CanSocketShit can_sock, EventLoopShit ev_loop, std::deque<can_frame> rx_buf, std::deque<can_frame> tx_buf)
    : can_socket_(std::move(can_sock)), event_loop_(std::move(ev_loop)), can_rx_buffer_(std::move(rx_buf)), can_tx_buffer_(std::move(tx_buf)) {}

void CycleStepShit::horse_steppin(int& critical_error) {
    if (!can_tx_buffer_.empty()) {
        process_send(critical_error);
        if (critical_error != 0 ) {
            return;
        }
    }

    if (const CANcer::SpanShit<epoll_event> ready_fds = event_loop_.wait(critical_error, 200);
        !ready_fds.empty()) {
        for (auto [fd_events, fd_data] : ready_fds) {
            if (fd_data.fd == can_socket_.get_socket_fd()) {
                if (fd_events & (EPOLLERR | EPOLLHUP)) {
                    critical_error = can_socket_.get_socket_error();
                    if (critical_error == 0) {
                        critical_error = EIO;
                        std::cerr << "EPOLLHUP without errno was occured" << std::endl;
                    }
                    break;
                }

                if (fd_events & EPOLLIN) {
                    process_read(critical_error);
                    if (critical_error != 0) {
                        break;
                    }
                }

                if (fd_events & EPOLLOUT) {
                    process_send(critical_error);
                    if (critical_error != 0) {
                        break;
                    }
                }
            }
        }
    }
}

void CycleStepShit::process_send(int& critical_error) {
    int soft_error = 0;
    while (!can_tx_buffer_.empty()) {
        while (soft_error == 0) {
            if (const ssize_t sent_frame = can_socket_.send_frame(can_tx_buffer_.front(), soft_error);
                sent_frame == sizeof(can_frame)) {
                can_tx_buffer_.pop_front();
                if (can_tx_buffer_.empty()) break;
            }
        }

        if (soft_error != 0) {
            if (soft_error == EAGAIN) {
                break;
            }

            if (soft_error == EINTR) {
                soft_error = 0;
                continue;
            }

            critical_error = soft_error;
            break;
        }
    }
}

void CycleStepShit::process_read(int& critical_error) {
    int soft_error = 0;
    while (soft_error == 0) {
        can_frame frame_to_receive {};
        if (const ssize_t read_frame = can_socket_.read_frame(frame_to_receive, soft_error);
            read_frame == sizeof(can_frame)) {
            can_rx_buffer_.push_back(frame_to_receive);
        }

        if (soft_error != 0) {
            if (soft_error == EAGAIN) {
                break;
            }

            if (soft_error == EINTR) {
                soft_error = 0;
                continue;
            }

            critical_error = soft_error;
            break;
        }
    }
}