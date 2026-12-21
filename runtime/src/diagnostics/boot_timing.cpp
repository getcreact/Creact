#include "diagnostics/boot_timing.h"

#include "diagnostics/log.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <optional>
#include <utility>
#include <vector>

namespace creact::diag {
    namespace {
        struct Entry {
            const char *name;
            double ms;
            int count;
        };

        std::mutex phasesMutex;
        std::vector<Entry> recordedPhases;
        std::optional<std::chrono::steady_clock::time_point> origin;

        bool computeEnabled() {
            const char *v = std::getenv("CREACT_BOOT_TIMING");
            if (!v || !*v) return false;

            return std::strcmp(v, "0") != 0;
        }

        void ensureOrigin() {
            if (!origin) origin = std::chrono::steady_clock::now();
        }
    }

    bool bootTimingEnabled() {
        static const bool on = computeEnabled();

        return on;
    }

    namespace {
        void addToPhase(const char *phase, double ms) {
            for (auto &e: recordedPhases) {
                if (std::strcmp(e.name, phase) == 0) {
                    e.ms += ms;
                    e.count++;

                    return;
                }
            }
            recordedPhases.push_back(Entry{phase, ms, 1});
        }
    }

    void recordPhase(const char *phase, double ms) {
        if (!bootTimingEnabled() || !phase) return;

        std::lock_guard lock(phasesMutex);
        ensureOrigin();
        addToPhase(phase, ms);
    }

    void markMilestone(const char *phase) {
        if (!bootTimingEnabled() || !phase) return;

        std::lock_guard lock(phasesMutex);
        if (!origin) {
            ensureOrigin();
            addToPhase(phase, 0.0);

            return;
        }

        const auto now = std::chrono::steady_clock::now();
        addToPhase(phase, std::chrono::duration<double, std::milli>(now - *origin).count());
    }

    namespace {
        void resetPhases() {
            recordedPhases.clear();
            origin.reset();
        }

        std::vector<Entry> takePhasesLongestFirst() {
            std::lock_guard lock(phasesMutex);
            std::vector<Entry> taken = std::move(recordedPhases);
            resetPhases();
            std::stable_sort(taken.begin(), taken.end(), [](const Entry &a, const Entry &b) { return a.ms > b.ms; });

            return taken;
        }

        bool isMilestone(const Entry &e) {
            return std::strncmp(e.name, "boot.", 5) == 0;
        }

        double measuredWork(const std::vector<Entry> &entries) {
            double total = 0.0;
            for (const auto &e: entries) {
                if (!isMilestone(e)) total += e.ms;
            }

            return total;
        }

        void logPhase(const Entry &e, double total) {
            if (isMilestone(e)) {
                CREACT_LOG_INFO("  %-34s %9.2fms   (since first probe)", e.name, e.ms);

                return;
            }

            const double pct = total > 0.0 ? (e.ms / total) * 100.0 : 0.0;
            if (e.count > 1) {
                CREACT_LOG_INFO("  %-34s %9.2fms  %5.1f%%  x%d", e.name, e.ms, pct, e.count);

                return;
            }

            CREACT_LOG_INFO("  %-34s %9.2fms  %5.1f%%", e.name, e.ms, pct);
        }
    }

    void reportPhases(const char *label) {
        if (!bootTimingEnabled()) return;

        const std::vector<Entry> phases = takePhasesLongestFirst();
        if (phases.empty()) return;

        const double total = measuredWork(phases);
        CREACT_LOG_INFO("boot timing [%s]: %zu phases, %.2fms of measured work", label ? label : "?", phases.size(),
                        total);
        for (const auto &e: phases) logPhase(e, total);
    }
}
