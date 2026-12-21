#ifndef CREACT_INPUT_ROUTER_EVENT_JSON_PATH_H
#define CREACT_INPUT_ROUTER_EVENT_JSON_PATH_H

#include "input/router/event_fields.h"

#include <string>

namespace creact {
    class JsonObject;

    constexpr int kPointerDecimals = 2;

    std::string withPath(const JsonObject &json, const NodePath &path, double timeMs = 0.0);

    std::string withPointerPath(const JsonObject &json, const PointerFields &f, const NodePath &path);
}

#endif
