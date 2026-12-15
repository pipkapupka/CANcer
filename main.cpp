#include <cstring>
#include <iostream>
#include <deque>

#include "EventLoopShit.h"
#include "CanSocketShit.h"

int main() {
    int create_cs_error = 0;
    const CanSocketShit can_socket(CanSocketShit::create(create_cs_error).value());
    std::cout << (create_cs_error ? "Есть ошибка при открытии сокета" : "Нет ошибки при открытии сокета") <<std::endl;

    int binding_error = 0;
    if (can_socket.binding("vcan0", binding_error)) {
        std::cout << "Нет ошибки при настройке сокета" << std::endl;
    } else {
        std::cout << "Есть ошибка при настройке сокета" << std::endl;
    }

    int create_ep_error = 0;
    EventLoopShit event_loop(EventLoopShit::create(create_ep_error).value());
    std::cout << (create_ep_error ? "Есть ошибка при создании epoll" : "Нет ошибки с созданием epoll") << std::endl;

    int ctl_error = 0;
    if (event_loop.ctl_add(can_socket.get_socket_fd(), EPOLLIN, ctl_error) == -1) {
        std::cerr << "Something goes wrong with epoll ctl" << std::endl;
    }
    std::cout << (ctl_error ? "Есть ошибка при настройке epoll" : "Нет ошибок при настройке epoll") << std::endl;

    std::deque<can_frame> frames_to_send;
    for (size_t i = 0; i < 500; ++i) {
        can_frame frame_to_send = {
            255,
            {8},
            0,0,0,
            {'D', 'E', 'A', 'D', 'B', 'E', 'E', 'F'}
        };
        frames_to_send.push_back(frame_to_send);
    }

    while (true) {
        // --- TxQueue parsing --- //
        while (!frames_to_send.empty()) {
            int success_on_write = 0, ctl_mod_error = 0;
            if (can_socket.send_frame(frames_to_send.front(), success_on_write) == sizeof(can_frame)) {
                frames_to_send.pop_front();
            } else {
                std::cout << strerror(success_on_write) << std::endl;
            }

            if (success_on_write == EAGAIN) {
                if (event_loop.ctl_mod(can_socket.get_socket_fd(), EPOLLIN | EPOLLOUT, ctl_mod_error) == -1) {
                    std::cout << strerror(ctl_mod_error) << std::endl;
                }
                break;
            }

            if (frames_to_send.empty()) {
                if (event_loop.ctl_mod(can_socket.get_socket_fd(), EPOLLIN, ctl_mod_error) == -1) {
                    std::cout << strerror(ctl_mod_error) << std::endl;
                }
                break;
            }
        }
        // ------------------------ //

        int wait_error = 0;
        SpanShit<epoll_event> ready = event_loop.wait(wait_error, 200);
        std::cout << (wait_error ? "Есть ошибка при ожидании дескрипторов в epoll" : "Нет ошибок при ожидании дескрипторов в epoll") << std::endl;
        if (!ready.empty()) {
            // разгребаем наполненный can сокет
            if (ready[0].events & EPOLLIN) {
                can_frame frame_to_receive{};
                if (int success_on_read = 0;
                    can_socket.read_frame(frame_to_receive, success_on_read) == sizeof(can_frame)) {
                    std::cout << "В сокет пришло: [" << std::hex << static_cast<int>(frame_to_receive.can_id) << "] [" << static_cast<int>(frame_to_receive.len) << "] ";
                    for (size_t i = 0; i < frame_to_receive.len; ++i) {
                        std::cout << std::hex << std::uppercase << static_cast<int>(frame_to_receive.data[i]) << " ";
                    }
                    std::cout << std::dec << std::endl;
                } else {
                    std::cout << "Битый кадр в сокете чё-то там" << std::endl;
                }
            }

            // отправляем кадры которые не смогли отправить в предыдущий шаг цикла
            if (ready[0].events & EPOLLOUT) {
                int ctl_mod_error = 0;
                // --- TxQueue parsing --- //
                while (!frames_to_send.empty()) {
                    int success_on_write = 0;
                    std::cout << "Отправляем кадры, которые не получилось отправить в предыдущий раз" << std::endl;
                    if (can_socket.send_frame(frames_to_send.front(), success_on_write) == sizeof(can_frame)) {
                        frames_to_send.pop_front();
                    } else {
                        std::cout << strerror(success_on_write) << std::endl;
                    }


                    if (success_on_write == EAGAIN) {
                        if (event_loop.ctl_mod(can_socket.get_socket_fd(), EPOLLIN | EPOLLOUT, ctl_mod_error) == -1) {
                            std::cout << strerror(ctl_mod_error) << std::endl;
                        }
                        break;
                    }

                    if (frames_to_send.empty()) {
                        if (event_loop.ctl_mod(can_socket.get_socket_fd(), EPOLLIN, ctl_mod_error) == -1) {
                            std::cout << strerror(ctl_mod_error) << std::endl;
                        }
                        break;
                    }
                }
                // ------------------------ //
            }
        }
    }
}