#include "layout/animation/motion_events.h"

#include "core/json_write.h"
#include "render/primitive_node.h"

namespace creact {
    namespace {
        const char *typeName(MotionEventType type) {
            switch (type) {
                case MotionEventType::TransitionRun: return "transitionrun";
                case MotionEventType::TransitionStart: return "transitionstart";
                case MotionEventType::TransitionEnd: return "transitionend";
                case MotionEventType::TransitionCancel: return "transitioncancel";
                case MotionEventType::AnimationStart: return "animationstart";
                case MotionEventType::AnimationIteration: return "animationiteration";
                case MotionEventType::AnimationEnd: return "animationend";
                case MotionEventType::AnimationCancel: return "animationcancel";
            }

            return "";
        }

        const char *nameField(MotionEventType type) {
            switch (type) {
                case MotionEventType::TransitionRun:
                case MotionEventType::TransitionStart:
                case MotionEventType::TransitionEnd:
                case MotionEventType::TransitionCancel: return "propertyName";
                case MotionEventType::AnimationStart:
                case MotionEventType::AnimationIteration:
                case MotionEventType::AnimationEnd:
                case MotionEventType::AnimationCancel: return "animationName";
            }

            return "animationName";
        }

        std::string eventJson(const MotionEvent &event, uint32_t sequence) {
            JsonObject o;
            o.string("type", typeName(event.type));
            o.verbatimString(nameField(event.type), event.name);
            o.number("elapsedTime", float(event.elapsedTime));
            o.string("pseudoElement", "");
            o.integer("seq", int32_t(sequence));

            return o.str();
        }

        std::vector<uint32_t> handlePath(const PrimitiveNode *node) {
            std::vector<uint32_t> path;
            for (const PrimitiveNode *n = node; n; n = n->parent) {
                if (n->handle != 0) path.push_back(n->handle);
            }

            return path;
        }
    }

    void MotionEventQueue::forget(const PrimitiveNode *node) {
        std::erase_if(events_, [&](const MotionEvent &e) { return e.node == node; });
    }

    std::vector<MotionDispatch> MotionEventQueue::drain() {
        std::vector<MotionDispatch> out;
        out.reserve(events_.size());
        for (const MotionEvent &e: events_)
            out.push_back({typeName(e.type), eventJson(e, nextSequence_++), handlePath(e.node)});
        events_.clear();

        return out;
    }
}
