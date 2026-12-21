#ifndef CREACT_ENGINE_JS_EXCEPTIONS_H
#define CREACT_ENGINE_JS_EXCEPTIONS_H

#include <quickjs.h>

#include <cstdint>
#include <string>

namespace creact::js {
    struct ThrowIncident {
        bool open = false;
        uint64_t suppressed = 0;
        double lastMs = 0.0;
    };

    std::string formatException(JSContext *ctx);

    void reportException(JSContext *ctx, const char *what);

    void noteCallSucceeded(JSContext *ctx);

    JSValue callReportingErrors(JSContext *ctx, JSValueConst fn, int argc, JSValueConst *argv, const char *what);
}

#endif
