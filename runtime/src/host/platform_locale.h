#ifndef CREACT_HOST_PLATFORM_LOCALE_H
#define CREACT_HOST_PLATFORM_LOCALE_H

#include "creact/creact.hpp"

#include "host/platform_conventions.h"

namespace creact {
    void resolveLocale(const PlatformConventions &in, PlatformConventions &out, ConventionProblems &problems);

    PlatformConventions withOsLocale(PlatformConventions c);
}

#endif
