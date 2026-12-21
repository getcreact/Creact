#include "input/router/velocity_tracker.h"

#include <algorithm>

namespace creact {
    namespace {
        constexpr double kVelocityWindowMs = 100.0;
        constexpr double kRestBeforeLiftMs = 40.0;
    }

    void VelocityTracker::reset() {
        count_ = 0;
        head_ = 0;
    }

    void VelocityTracker::add(double timeMs, float x, float y) {
        samples_[head_] = Sample{timeMs, x, y};
        head_ = (head_ + 1) % kCapacity;
        count_ = std::min(count_ + 1, kCapacity);
    }

    Velocity VelocityTracker::velocity(double liftMs) const {
        if (count_ < 2 || liftMs - newest(0).t > kRestBeforeLiftMs) return {};

        const int count = samplesInWindow();
        if (count < 2) return {};

        return slopeOver(count);
    }

    const VelocityTracker::Sample &VelocityTracker::newest(int age) const {
        return samples_[(head_ + kCapacity - 1 - age) % kCapacity];
    }

    int VelocityTracker::samplesInWindow() const {
        int count = 0;
        while (count < count_ && newest(0).t - newest(count).t <= kVelocityWindowMs) ++count;

        return count;
    }

    Velocity VelocityTracker::slopeOver(int count) const {
        double sumT = 0.0;
        double sumX = 0.0;
        double sumY = 0.0;
        for (int i = 0; i < count; ++i) {
            sumT += newest(i).t;
            sumX += newest(i).x;
            sumY += newest(i).y;
        }

        const double meanT = sumT / count;
        const double meanX = sumX / count;
        const double meanY = sumY / count;
        double varianceT = 0.0;
        double covarianceX = 0.0;
        double covarianceY = 0.0;
        for (int i = 0; i < count; ++i) {
            const Sample &s = newest(i);
            const double dt = s.t - meanT;
            varianceT += dt * dt;
            covarianceX += dt * (s.x - meanX);
            covarianceY += dt * (s.y - meanY);
        }

        if (varianceT <= 0.0) return {};

        return {float(covarianceX / varianceT * 1000.0), float(covarianceY / varianceT * 1000.0)};
    }
}
