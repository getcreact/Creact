#include "layout/yoga/layout_warn.h"

#include "diagnostics/log.h"

#include <string>

namespace creact {
    namespace {
        constexpr const char *kLayoutPrefix = "layout:";
    }

    void warnLayoutOnce(std::string_view id, const char *message) {
        diag::warnOnce(std::string(kLayoutPrefix).append(id), "layout: %s", message);
    }

    size_t layoutWarningCount() {
        return diag::warnOnceCount(kLayoutPrefix);
    }

    void resetLayoutWarnings() {
        diag::resetWarnOnce(kLayoutPrefix);
    }
}
