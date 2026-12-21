#ifndef CREACT_INPUT_ROUTER_WINDOW_TRACKER_H
#define CREACT_INPUT_ROUTER_WINDOW_TRACKER_H

#include "creact/creact_event.h"

#include <string_view>

namespace creact {
    class RouterContext;

    class WindowTracker {
    public:
        explicit WindowTracker(RouterContext &ctx) : ctx_(ctx) {}

        void onEvent(creact_event_type type);

        void noteViewport(float width, float height);

        void setInitialState(bool focused, bool hidden);

        bool focused() const { return focused_; }

        bool hidden() const { return hidden_; }

    private:
        void send(std::string_view json);

        void setVisibility(bool hidden);

        void setFocused(bool focused);

        RouterContext &ctx_;
        float width_ = 0.0f;
        float height_ = 0.0f;
        bool sized_ = false;
        bool hidden_ = false;
        bool focused_ = true;
    };
}

#endif
