#include "render/style/animator.h"

#include <chrono>

namespace creact {
    namespace {
        double (*gClockOverride)() = nullptr;
    }

    void setNowMsOverrideForTesting(double (*clock)()) {
        gClockOverride = clock;
    }

    double nowMs() {
        if (gClockOverride) return gClockOverride();

        using clock = std::chrono::steady_clock;
        static const auto epoch = clock::now();

        return std::chrono::duration<double, std::milli>(clock::now() - epoch).count();
    }
}
