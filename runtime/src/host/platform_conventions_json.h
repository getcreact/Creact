#ifndef CREACT_HOST_PLATFORM_CONVENTIONS_JSON_H
#define CREACT_HOST_PLATFORM_CONVENTIONS_JSON_H

#include "creact/creact.hpp"

#include "core/json_write.h"

namespace creact {
    void appendMediaFeatures(JsonObject &json, const PlatformConventions &resolved);

    JsonObject platformConventionsJson(const PlatformConventions &resolved);
}

#endif
