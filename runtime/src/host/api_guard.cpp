#include "host/api_guard.h"

#include "diagnostics/log.h"
#include "host/host_impl.h"

#include <exception>

namespace creact {
    std::string describeCurrentException() {
        try {
            throw;
        } catch (const std::exception &e) {
            return e.what();
        } catch (...) {
            return "unknown exception";
        }
    }

    void reportEscapedException(creact_host *host, const char *where) noexcept {
        try {
            const std::string message = std::string(where) + " threw: " + describeCurrentException();
            if (host) {
                host->recordFailure(message);

                return;
            }

            CREACT_LOG_ERROR("%s", message.c_str());
        } catch (...) {
        }
    }
}
