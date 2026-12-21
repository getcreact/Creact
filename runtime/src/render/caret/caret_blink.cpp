#include "render/caret/caret_blink.h"

#include "text_edit/field_layout.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace creact {
    namespace {
        constexpr double kToggleSlackMs = 1.0;

        bool showsCaret(const PrimitiveNode &n) {
            return text_edit::showsFocus(n) && n.layout.w > 0.0f && n.layout.h > 0.0f;
        }

        bool setCaretVisible(PrimitiveNode &node, bool visible) {
            if (node.input().caretVisible == visible) return false;

            node.editInput().caretVisible = visible;

            return true;
        }
    }

    void CaretBlink::setIntervalMs(int intervalMs) {
        intervalMs_ = std::max(0, intervalMs);
    }

    void CaretBlink::setTimeoutMs(int timeoutMs) {
        timeoutMs_ = std::max(0, timeoutMs);
    }

    void CaretBlink::track(PrimitiveNode *node) {
        if (!node || node->type != PrimitiveType::TextInput) return;

        if (std::none_of(entries_.begin(), entries_.end(), [&](const Entry &e) { return e.node == node; })) {
            entries_.push_back(Entry{node});
        }
    }

    void CaretBlink::forget(PrimitiveNode *node) {
        std::erase_if(entries_, [&](const Entry &e) { return e.node == node; });
    }

    bool CaretBlink::update(double nowMs) {
        bool toggled = false;
        for (Entry &e: entries_) {
            PrimitiveNode &n = *e.node;
            if (!showsCaret(n)) {
                e.active = false;
                setCaretVisible(n, true);
                continue;
            }

            if (!e.active || !e.matches(n)) e.restart(n, nowMs);

            toggled = setCaretVisible(n, visibleAt(e, nowMs)) || toggled;
        }

        return toggled;
    }

    float CaretBlink::secondsUntilNextToggle(double nowMs) const {
        if (!blinks()) return std::numeric_limits<float>::infinity();

        double soonest = std::numeric_limits<double>::infinity();
        for (const Entry &e: entries_) {
            if (!e.active || !showsCaret(*e.node)) continue;

            soonest = std::min(soonest, nextToggleMs(e, nowMs) - elapsedMs(e, nowMs));
        }

        return static_cast<float>(soonest / 1000.0);
    }

    double CaretBlink::phaseOf(const Entry &e, double nowMs) const {
        return std::floor(elapsedMs(e, nowMs) / intervalMs_);
    }

    bool CaretBlink::timedOut(const Entry &e, double nowMs) const {
        return timeoutMs_ > 0 && elapsedMs(e, nowMs) >= timeoutMs_;
    }

    double CaretBlink::nextToggleMs(const Entry &e, double nowMs) const {
        const double toggle = (phaseOf(e, nowMs) + 1.0) * intervalMs_;
        if (timeoutMs_ == 0 || toggle < timeoutMs_) return toggle;

        return visibleAt(e, nowMs) ? std::numeric_limits<double>::infinity() : double(timeoutMs_);
    }

    bool CaretBlink::visibleAt(const Entry &e, double nowMs) const {
        return !blinks() || timedOut(e, nowMs) || std::fmod(phaseOf(e, nowMs), 2.0) == 0.0;
    }

    double CaretBlink::elapsedMs(const Entry &e, double nowMs) {
        return std::max(0.0, nowMs - e.startMs) + kToggleSlackMs;
    }
}
