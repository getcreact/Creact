#include "input/router/window_event_json.h"

#include "core/json_write.h"

namespace creact {
    namespace {
        constexpr int kSizeDecimals = 2;

        JsonObject windowJson(const char *type) {
            JsonObject json;
            json.string("type", type);
            json.boolean("window", true);

            return json;
        }
    }

    std::string windowEventJson(const char *type) {
        return windowJson(type).str();
    }

    std::string windowResizeJson(float width, float height) {
        JsonObject json = windowJson("resize");
        json.fixed("width", width, kSizeDecimals);
        json.fixed("height", height, kSizeDecimals);

        return json.str();
    }

    std::string windowVisibilityJson(bool hidden) {
        JsonObject json = windowJson("visibilitychange");
        json.boolean("hidden", hidden);

        return json.str();
    }
}
