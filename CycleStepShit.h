#pragma once

#include <linux/can.h>
#include <deque>
#include <optional>

#include "CanSocketShit.h"
#include "EventLoopShit.h"
#include "SpanShit.h"

class CycleStepShit {
public:
    static std::optional<CycleStepShit> create(int& error);
    ~CycleStepShit()                                         = default;
    CycleStepShit(const CycleStepShit&)                      = delete;
    CycleStepShit& operator=(const CycleStepShit&)           = delete;
    CycleStepShit(CycleStepShit&& other) noexcept            = default;
    CycleStepShit& operator=(CycleStepShit&& other) noexcept = default;

    void horse_steppin(int& critical_error); // sun arrow reference xd

private:
    CycleStepShit(CanSocketShit can_sock, EventLoopShit ev_loop, std::deque<can_frame> rx_buf, std::deque<can_frame> tx_buf);

    void process_send(int& critical_error);
    void process_read(int& critical_error);

    CanSocketShit can_socket_;
    EventLoopShit event_loop_;
    std::deque<can_frame> can_rx_buffer_;
    std::deque<can_frame> can_tx_buffer_;
};