#ifndef CREACT_INPUT_ROUTER_VELOCITY_TRACKER_H
#define CREACT_INPUT_ROUTER_VELOCITY_TRACKER_H

#include <array>

namespace creact {
    struct Velocity {
        float x = 0.0f;
        float y = 0.0f;
    };

    class VelocityTracker {
    public:
        void reset();

        void add(double timeMs, float x, float y);

        Velocity velocity(double liftMs) const;

    private:
        static constexpr int kCapacity = 20;

        struct Sample {
            double t = 0.0;
            float x = 0.0f;
            float y = 0.0f;
        };

        const Sample &newest(int age) const;

        int samplesInWindow() const;

        Velocity slopeOver(int count) const;

        std::array<Sample, kCapacity> samples_{};
        int count_ = 0;
        int head_ = 0;
    };
}

#endif
