#ifndef CREACT_SMOKE_LOGGING_ROUTER_H
#define CREACT_SMOKE_LOGGING_ROUTER_H

#include "log.h"

#include <creact/creact.hpp>

#include <functional>
#include <string>
#include <string_view>

namespace creact::smoke {
    class LoggingRouter final : public IBridgeRouter {
    public:
        int dispatchCount = 0;
        int queryCount = 0;

        void onDispatch(std::string_view json) override {
            ++dispatchCount;
            logf("[bridge] dispatch #%d: %.*s\n", dispatchCount, int(json.size()), json.data());
        }

        void onQuery(std::string name, std::string payload, std::function<void(bool, std::string)> done) override {
            ++queryCount;
            logf("[bridge] query #%d: name=%s payload=%s\n", queryCount, name.c_str(), payload.c_str());
            if (done) done(true, "{}");
        }
    };
}

#endif
