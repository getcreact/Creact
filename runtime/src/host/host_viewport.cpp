#include "host/host_viewport.h"

#include "core/json_write.h"
#include "core/math.h"
#include "host/platform_conventions_json.h"

namespace creact {
    namespace {
        JsonObject safeAreaJson(const SafeAreaInsets &physical, float scale) {
            JsonObject json;
            json.number("top", physical.top / scale);
            json.number("right", physical.right / scale);
            json.number("bottom", physical.bottom / scale);
            json.number("left", physical.left / scale);

            return json;
        }

        const char *colorSchemeName(creact_color_scheme scheme) {
            return scheme == CREACT_COLOR_SCHEME_DARK ? "dark" : "light";
        }
    }

    float HostViewport::softKeyboardInset() const {
        return physicalSoftKeyboardInset_ / positiveOrOne(info_.deviceScale);
    }

    float HostViewport::visibleBottom() const {
        return float(info_.logicalHeight) - softKeyboardInset();
    }

    std::string HostViewport::toJSON() const {
        const float scale = positiveOrOne(info_.deviceScale);

        JsonObject json;
        json.number("width", float(info_.logicalWidth));
        json.number("height", float(info_.logicalHeight));
        json.object("safeArea", safeAreaJson(physicalSafeArea_, scale));
        json.number("softKeyboardInset", softKeyboardInset());
        json.string("colorScheme", colorSchemeName(info_.conventions.colorScheme));
        json.number("deviceScale", scale);

        appendMediaFeatures(json, info_.conventions);

        return json.str();
    }
}
