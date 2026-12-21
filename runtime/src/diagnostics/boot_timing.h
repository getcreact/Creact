#ifndef CREACT_DIAGNOSTICS_BOOT_TIMING_H
#define CREACT_DIAGNOSTICS_BOOT_TIMING_H

#include <chrono>

namespace creact::diag {
    bool bootTimingEnabled();

    void recordPhase(const char *phase, double ms);

    void markMilestone(const char *phase);

    void reportPhases(const char *label);

    class ScopedPhase {
    public:
        explicit ScopedPhase(const char *name) : name_(name), on_(bootTimingEnabled()) {
            if (on_) t0_ = std::chrono::steady_clock::now();
        }

        ~ScopedPhase() {
            if (!on_) return;

            const auto t1 = std::chrono::steady_clock::now();
            recordPhase(name_, std::chrono::duration<double, std::milli>(t1 - t0_).count());
        }

        ScopedPhase(const ScopedPhase &) = delete;

        ScopedPhase &operator=(const ScopedPhase &) = delete;

    private:
        const char *name_;
        bool on_;
        std::chrono::steady_clock::time_point t0_{};
    };
}

#define CREACT_BOOT_CAT2(a, b) a##b
#define CREACT_BOOT_CAT(a, b) CREACT_BOOT_CAT2(a, b)
#define CREACT_BOOT_PHASE(name) ::creact::diag::ScopedPhase CREACT_BOOT_CAT(_creact_boot_phase_, __LINE__)(name)

#endif
