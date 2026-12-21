#ifndef CREACT_HOST_API_GUARD_H
#define CREACT_HOST_API_GUARD_H

#include "creact/creact.h"

#include <string>
#include <utility>

namespace creact {
    std::string describeCurrentException();

    void reportEscapedException(creact_host *host, const char *where) noexcept;

    template<typename R, typename Fn>
    R guarded(creact_host *host, const char *where, R fallback, Fn &&fn) noexcept {
        try {
            return std::forward<Fn>(fn)();
        } catch (...) {
            reportEscapedException(host, where);
        }

        return fallback;
    }

    template<typename Fn>
    void guarded(creact_host *host, const char *where, Fn &&fn) noexcept {
        try {
            std::forward<Fn>(fn)();
        } catch (...) {
            reportEscapedException(host, where);
        }
    }
}

#endif
