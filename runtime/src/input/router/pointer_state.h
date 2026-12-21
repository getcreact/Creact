#ifndef CREACT_INPUT_ROUTER_POINTER_STATE_H
#define CREACT_INPUT_ROUTER_POINTER_STATE_H

#include "input/router/pointer_sample.h"

#include <cstdint>
#include <vector>

namespace creact {
    class RouterContext;

    uint32_t buttonBit(int button);

    class PointerState {
    public:
        explicit PointerState(RouterContext &ctx) : ctx_(ctx) {}

        void stampDown(PointerSample &p);

        void stampUp(PointerSample &p);

        uint32_t buttons() const;

        uint32_t buttons(uint32_t pointerId) const;

        void cancel();

    private:
        struct HeldButtons {
            uint32_t pointerId;
            uint32_t bits;
        };

        bool continuesSeries(const PointerSample &p) const;

        uint32_t &heldFor(uint32_t pointerId);

        void dropReleased();

        RouterContext &ctx_;
        std::vector<HeldButtons> held_;
        int clicks_ = 0;
        int lastButton_ = -1;
        double lastPressMs_ = 0.0;
        float seriesX_ = 0.0f;
        float seriesY_ = 0.0f;
    };
}

#endif
