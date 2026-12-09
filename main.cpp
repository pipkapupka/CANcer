#include <net/if.h>
#include <sys/socket.h>
#include <linux/can.h>
#include <sys/epoll.h>

#include <iostream>
#include <unistd.h>

#include "EventLoopShit.h"

int main() {
    // --- CanSocketShit --- //
    struct sockaddr_can can_addr{};

    const int can_socket = socket(AF_CAN, SOCK_RAW | SOCK_NONBLOCK | SOCK_CLOEXEC, CAN_RAW);
    if (can_socket == -1) {
        std::cerr << "Something goes wrong with socket opening" << std::endl;
        return 1;
    }

    can_addr.can_family = AF_CAN;
    can_addr.can_ifindex = static_cast<int>(if_nametoindex("vcan0"));
    if (can_addr.can_ifindex == 0) {
        std::cerr << "Forgot to create vcan0" << std::endl;
        return 1;
    }

    if (bind(can_socket, reinterpret_cast<sockaddr *>(&can_addr), sizeof(can_addr)) == -1) {
        std::cerr << "Something goes wrong with binding" << std::endl;
    }
    // ---------------------- //

    // --- EventLoopShit ---
    int create_error = 0;
    EventLoopShit event_loop((EventLoopShit::create(create_error).value()));
    std::cout << (create_error ? "Есть ошибка при создании epoll" : "Нет ошибки с созданием epoll") << std::endl;

    epoll_event can_socket_event {};
    can_socket_event.events = EPOLLIN;
    can_socket_event.data.fd = can_socket;

    int ctl_error = 0;
    if (event_loop.ctl_add(can_socket, can_socket_event.events, ctl_error) == -1) {
        std::cerr << "Something goes wrong with epoll ctl" << std::endl;
    }
    std::cout << (ctl_error ? "Есть ошибка при настройке epoll" : "Нет ошибок при настройке epoll") << std::endl;

    while (true) {
        can_frame frame_to_send = {
            255,
            8,
            0,0,0,
            {'D', 'E', 'A', 'D', 'B', 'E', 'E', 'F'}
        };

        if (write(can_socket, &frame_to_send, sizeof(can_frame))) {
            std::cout << "Сделали грязь и отправили кадр в сокет" << std::endl;
        }

        int wait_error = 0;
        SpanShit<epoll_event> ready = event_loop.wait(wait_error, 200);
        std::cout << (wait_error ? "Есть ошибка при ожидании дескрипторов в epoll" : "Нет ошибок при ожидании дескрипторов в epoll") << std::endl;
        // TODO: add errno validation
        // if (ready == -1) {
        //     std::cerr << "Something goes wrong with epoll waiting" << std::endl;
        // }

        can_frame frame_to_receive{};

        if (!ready.empty()) {
            if (ready[0].events & EPOLLIN) {
                if (read(can_socket, &frame_to_receive, sizeof(can_frame)) != -1) {
                    std::cout << "There is something in socket: [" <<
                    std::hex << static_cast<int>(frame_to_receive.can_id) << "] ["
                             << static_cast<int>(frame_to_receive.len) << "] ";
                    for (size_t i = 0; i < frame_to_receive.len; ++i) {
                        std::cout << std::hex << std::uppercase << static_cast<int>(frame_to_receive.data[i]) << " ";
                    }
                    std::cout << std::dec << std::endl;
                }
            }
        }
    }
}
