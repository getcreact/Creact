#ifndef CREACT_LAYOUT_ANIMATION_MOTION_EVENTS_H
#define CREACT_LAYOUT_ANIMATION_MOTION_EVENTS_H

#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace creact {
    struct PrimitiveNode;

    enum class MotionEventType : uint8_t {
        TransitionRun,
        TransitionStart,
        TransitionEnd,
        TransitionCancel,
        AnimationStart,
        AnimationIteration,
        AnimationEnd,
        AnimationCancel,
    };

    struct MotionEvent {
        MotionEventType type = MotionEventType::TransitionEnd;
        PrimitiveNode *node = nullptr;
        std::string name;
        double elapsedTime = 0;
    };

    struct MotionDispatch {
        std::string_view type;
        std::string json;
        std::vector<uint32_t> path;
    };

    class MotionEventQueue {
    public:
        void push(MotionEvent event) { events_.push_back(std::move(event)); }

        bool empty() const { return events_.empty(); }

        void forget(const PrimitiveNode *node);

        std::vector<MotionDispatch> drain();

    private:
        std::vector<MotionEvent> events_;
        uint32_t nextSequence_ = 1;
    };
}

#endif
