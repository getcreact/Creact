#ifndef CREACT_CORE_STEADY_CLOCK_H
#define CREACT_CORE_STEADY_CLOCK_H

#include <chrono>

namespace creact {
    inline double steadyClockMs() {
        using namespace std::chrono;

        return duration<double, std::milli>(steady_clock::now().time_since_epoch()).count();
    }
}

#endif
