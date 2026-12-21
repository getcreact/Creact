#ifndef CREACT_INPUT_ROUTER_WINDOW_EVENT_JSON_H
#define CREACT_INPUT_ROUTER_WINDOW_EVENT_JSON_H

#include <string>

namespace creact {
    std::string windowEventJson(const char *type);

    std::string windowResizeJson(float width, float height);

    std::string windowVisibilityJson(bool hidden);
}

#endif
