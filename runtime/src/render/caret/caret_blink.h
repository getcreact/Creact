#ifndef CREACT_RENDER_CARET_CARET_BLINK_H
#define CREACT_RENDER_CARET_CARET_BLINK_H

#include "render/primitive_node.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace creact {
    constexpr int kDefaultCaretBlinkMs = 530;

    class CaretBlink {
    public:
        void setIntervalMs(int intervalMs);

        void setTimeoutMs(int timeoutMs);

        void track(PrimitiveNode *node);

        void forget(PrimitiveNode *node);

        bool update(double nowMs);

        float secondsUntilNextToggle(double nowMs) const;

        size_t trackedCount() const { return entries_.size(); }

    private:
        struct Entry {
            PrimitiveNode *node = nullptr;
            bool active = false;
            size_t valueSize = 0;
            int caretPos = 0;
            uint32_t revision = 0;
            double startMs = 0.0;

            bool matches(const PrimitiveNode &n) const {
                return n.input().caretPos == caretPos && n.input().edit.revision == revision &&
                       n.paint.textValue.size() == valueSize;
            }

            void restart(const PrimitiveNode &n, double nowMs) {
                active = true;
                valueSize = n.paint.textValue.size();
                caretPos = n.input().caretPos;
                revision = n.input().edit.revision;
                startMs = nowMs;
            }
        };

        bool blinks() const { return intervalMs_ > 0; }

        static double elapsedMs(const Entry &e, double nowMs);

        double phaseOf(const Entry &e, double nowMs) const;

        bool timedOut(const Entry &e, double nowMs) const;

        double nextToggleMs(const Entry &e, double nowMs) const;

        bool visibleAt(const Entry &e, double nowMs) const;

        std::vector<Entry> entries_;
        int intervalMs_ = kDefaultCaretBlinkMs;
        int timeoutMs_ = 0;
    };
}

#endif
