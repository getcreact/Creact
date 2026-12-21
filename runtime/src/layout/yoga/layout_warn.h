#ifndef CREACT_LAYOUT_YOGA_LAYOUT_WARN_H
#define CREACT_LAYOUT_YOGA_LAYOUT_WARN_H

#include <cstddef>
#include <string_view>

namespace creact {
    void warnLayoutOnce(std::string_view id, const char *message);

    size_t layoutWarningCount();

    void resetLayoutWarnings();
}

#endif
