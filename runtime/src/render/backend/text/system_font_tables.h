#ifndef CREACT_RENDER_BACKEND_TEXT_SYSTEM_FONT_TABLES_H
#define CREACT_RENDER_BACKEND_TEXT_SYSTEM_FONT_TABLES_H

#include <span>

namespace creact {
    struct WellKnownFamily {
        const char *family;
        const char *files;
    };

    struct GenericFamilyDefaults {
        const char *systemUi;
        const char *sans;
        const char *serif;
        const char *mono;
        const char *cursive;
        const char *fantasy;
        const char *emoji;
        const char *math;
        const char *fangsong;
        const char *rounded;
    };

    std::span<const WellKnownFamily> wellKnownFamilyFiles();

    const GenericFamilyDefaults &genericFamilyDefaults();

    std::span<const char *const> systemFallbackFamilies();
}

#endif
