#ifndef CREACT_ENGINE_BINDINGS_INPUT_BINDINGS_H
#define CREACT_ENGINE_BINDINGS_INPUT_BINDINGS_H

#include "engine/js_runtime.h"

#include <quickjs.h>

#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace creact {
    struct InputSubscriber {
        uint32_t handle;
        JSValue fn;
    };

    struct InputSubscribers {
        std::unordered_map<uint64_t, InputSubscriber> byToken;
        uint64_t nextToken = 1;
        std::vector<InputSubscriber> spareMatching;
        std::vector<std::string> quietTypes;
    };

    bool inputTypeWanted(const InputSubscribers &subscribers, std::string_view type);

    InputDispatchResult dispatchToInputSubscribers(JSRuntime::Impl &impl, uint32_t handle, std::string_view eventJSON);

    void releaseInputSubscribers(JSContext *ctx, InputSubscribers &subscribers);
}

#endif
