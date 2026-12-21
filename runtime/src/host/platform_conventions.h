#ifndef CREACT_HOST_PLATFORM_CONVENTIONS_H
#define CREACT_HOST_PLATFORM_CONVENTIONS_H

#include "creact/creact.hpp"

#include "render/backend/text/system_fonts.h"

#include <string>

namespace creact {
    class ConventionProblems {
    public:
        explicit ConventionProblems(std::string *out) : out_(out) {}

        void add(const char *field, const std::string &value);

    private:
        std::string *out_;
    };

    PlatformConventions resolvePlatformConventions(const PlatformConventions &in, std::string *problems);

    SystemFontFamilies systemFontFamiliesOf(const PlatformConventions &c);
}

#endif
