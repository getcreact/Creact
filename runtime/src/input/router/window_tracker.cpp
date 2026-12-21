#include "input/router/window_tracker.h"

#include "input/router/context.h"
#include "input/router/window_event_json.h"

namespace creact {
    void WindowTracker::onEvent(creact_event_type type) {
        switch (type) {
            case CREACT_EVENT_WINDOW_FOCUS_GAINED:
                setVisibility(false);
                setFocused(true);
                break;
            case CREACT_EVENT_WINDOW_FOCUS_LOST: setFocused(false); break;
            case CREACT_EVENT_WINDOW_OCCLUDED:
            case CREACT_EVENT_APP_BACKGROUND: setVisibility(true); break;
            case CREACT_EVENT_WINDOW_EXPOSED:
            case CREACT_EVENT_APP_FOREGROUND:
            case CREACT_EVENT_APP_DID_RESUME: setVisibility(false); break;
            default: break;
        }
    }

    void WindowTracker::noteViewport(float width, float height) {
        if (width <= 0.0f || height <= 0.0f) return;

        if (!sized_) {
            width_ = width;
            height_ = height;
            sized_ = true;

            return;
        }

        if (width == width_ && height == height_) return;

        const bool wasPortrait = height_ > width_;
        width_ = width;
        height_ = height;
        send(windowResizeJson(width, height));
        if ((height > width) != wasPortrait) send(windowEventJson("orientationchange"));
    }

    void WindowTracker::setInitialState(bool focused, bool hidden) {
        focused_ = focused;
        hidden_ = hidden;
    }

    void WindowTracker::send(std::string_view json) {
        if (ctx_.root) ctx_.dispatch(ctx_.root, json);
    }

    void WindowTracker::setVisibility(bool hidden) {
        if (hidden_ == hidden) return;

        hidden_ = hidden;
        send(windowVisibilityJson(hidden));
    }

    void WindowTracker::setFocused(bool focused) {
        if (focused_ == focused) return;

        focused_ = focused;
        send(windowEventJson(focused ? "focus" : "blur"));
    }
}
