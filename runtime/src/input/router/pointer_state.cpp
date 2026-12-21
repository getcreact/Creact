#include "input/router/pointer_state.h"

#include "input/router/context.h"

#include "creact/creact_event.h"

#include <cmath>

namespace creact {
    uint32_t buttonBit(int button) {
        switch (button) {
            case CREACT_POINTER_BUTTON_PRIMARY: return 1u;
            case CREACT_POINTER_BUTTON_SECONDARY: return 2u;
            case CREACT_POINTER_BUTTON_MIDDLE: return 4u;
            case CREACT_POINTER_BUTTON_X1: return 8u;
            case CREACT_POINTER_BUTTON_X2: return 16u;
            default: return 0u;
        }
    }

    bool PointerState::continuesSeries(const PointerSample &p) const {
        const float slop = ctx_.doubleClickDistance();

        return clicks_ > 0 && p.button == lastButton_ && p.timeMs - lastPressMs_ <= ctx_.doubleClickMs() &&
               std::fabs(p.x - seriesX_) <= slop && std::fabs(p.y - seriesY_) <= slop;
    }

    void PointerState::stampDown(PointerSample &p) {
        if (continuesSeries(p)) {
            ++clicks_;
        } else {
            clicks_ = 1;
            seriesX_ = p.x;
            seriesY_ = p.y;
        }

        lastButton_ = p.button;
        lastPressMs_ = p.timeMs;
        uint32_t &bits = heldFor(p.id);
        bits |= buttonBit(p.button);
        p.buttons = bits;
        p.clicks = clicks_;
    }

    void PointerState::stampUp(PointerSample &p) {
        uint32_t &bits = heldFor(p.id);
        bits &= ~buttonBit(p.button);
        p.buttons = bits;
        p.clicks = clicks_;
        dropReleased();
    }

    void PointerState::cancel() {
        held_.clear();
        clicks_ = 0;
    }

    uint32_t PointerState::buttons() const {
        uint32_t all = 0;
        for (const HeldButtons &h: held_) all |= h.bits;

        return all;
    }

    uint32_t PointerState::buttons(uint32_t pointerId) const {
        for (const HeldButtons &h: held_) {
            if (h.pointerId == pointerId) return h.bits;
        }

        return 0;
    }

    uint32_t &PointerState::heldFor(uint32_t pointerId) {
        for (HeldButtons &h: held_) {
            if (h.pointerId == pointerId) return h.bits;
        }

        return held_.emplace_back(HeldButtons{pointerId, 0}).bits;
    }

    void PointerState::dropReleased() {
        std::erase_if(held_, [](const HeldButtons &h) { return h.bits == 0; });
    }
}
