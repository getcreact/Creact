#ifndef CREACT_ENGINE_SCHEDULING_BRIDGE_PUMP_H
#define CREACT_ENGINE_SCHEDULING_BRIDGE_PUMP_H

#include "engine/js_runtime.h"

#include <quickjs.h>

#include <cstdint>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace creact {
    struct BridgeEvents {
        std::unordered_map<uint64_t, JSValue> subscribers;
        uint64_t nextToken = 1;

        mutable std::mutex pendingMu;
        std::vector<std::string> pending;
        std::vector<std::string> delivering;
    };

    void deliverBridgeEvents(JSRuntime::Impl &impl);

    bool hasPendingBridgeEvents(const BridgeEvents &events);

    void releaseBridgeEvents(JSContext *ctx, BridgeEvents &events);
}

#endif
