#ifndef CREACT_HOST_C_CONVENTIONS_H
#define CREACT_HOST_C_CONVENTIONS_H

#include "creact/creact.hpp"

#include <optional>
#include <string>

namespace creact {
    std::optional<PlatformConventions> convertPlatformConventions(const creact_platform_conventions *in,
                                                                  std::string *problems, std::string *error);
}

#endif
