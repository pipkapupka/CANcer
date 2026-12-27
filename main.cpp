#include <cstring>
#include <iostream>

#include "CycleStepShit.h"

int main() {
    int error = 0;
    auto cycle_step = CycleStepShit::create(error);
    if (!cycle_step.has_value()) {
        return -1;
    }

    while (true) {
        if (error == EINTR) {
            error = 0;
            continue;
        }
        if (error != 0) break;
        cycle_step.value().horse_steppin(error);
    }

    std::cerr << strerror(error) << std::endl;
    return 0;
}