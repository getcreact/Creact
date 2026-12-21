#include "engine/bindings/time_zone_hook.h"

#include "diagnostics/log.h"
#include "engine/bindings/web_platform.h"
#include "engine/runtime_impl.h"

#include <quickjs.h>

#include <optional>

namespace creact {
#if defined(JS_CREACT_RUNTIME_TZ_HOOK)
    namespace {
        std::optional<int32_t> minutesEastOf(IWebPlatform &platform, int64_t timeMs) {
            try {
                return platform.timeZoneOffsetMinutesEast(double(timeMs));
            } catch (...) {
                diag::warnOnce("timezone:offset-threw",
                               "the time zone offset hook threw, so dates use the system time zone");

                return std::nullopt;
            }
        }

        int platformOffset(int64_t timeMs, int *offsetMinutes, void *opaque) {
            const std::optional<int32_t> minutesEast = minutesEastOf(*static_cast<IWebPlatform *>(opaque), timeMs);
            if (!minutesEast) return 0;

            *offsetMinutes = -*minutesEast;

            return 1;
        }
    }

    void installTimeZoneHook(JSRuntime::Impl &impl) {
        if (impl.opts.platform) JS_SetTimezoneOffsetFunc(impl.rt, platformOffset, impl.opts.platform);
    }

    void releaseTimeZoneHook(JSRuntime::Impl &impl) {
        JS_SetTimezoneOffsetFunc(impl.rt, nullptr, nullptr);
    }

    bool timeZoneHookAvailable() {
        return true;
    }
#else
    void installTimeZoneHook(JSRuntime::Impl &) {
    }

    void releaseTimeZoneHook(JSRuntime::Impl &) {
    }

    bool timeZoneHookAvailable() {
        return false;
    }
#endif
}
