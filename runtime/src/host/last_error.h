#ifndef CREACT_HOST_LAST_ERROR_H
#define CREACT_HOST_LAST_ERROR_H

#include "diagnostics/log.h"

#include <string>
#include <utility>

namespace creact {
    class LastError {
    public:
        void record(std::string message) {
            CREACT_LOG_ERROR("%s", message.c_str());
            message_ = std::move(message);
        }

        const char *message() const { return message_.c_str(); }

    private:
        std::string message_;
    };
}

#endif
