#define DOCTEST_CONFIG_IMPLEMENT
#include <doctest/doctest.h>

#include "buffered_log.h"
#include "render/backend/text/font_atlas.h"
#include "skipped_cases.h"

#include <cstdio>

namespace creact::test {
    bool systemFontAvailable() {
        FontAtlas atlas;
        atlas.loadFonts("");

        return atlas.hasFonts();
    }

    int failWithoutSystemFont() {
        std::fprintf(stderr, "[creact_unit] no usable system font, and %s is set, so this is a failure.\n",
                     requireVariable(Missing::SystemFont));

        return 1;
    }
}

int main(int argc, char **argv) {
    using namespace creact::test;

    installBufferedLogSink();
    doctest::Context context(argc, argv);

    if (!systemFontAvailable()) {
        if (isRequired(Missing::SystemFont)) return failWithoutSystemFont();

        std::fprintf(stderr, "[creact_unit] no usable system font, excluding the "
                             "\"font-atlas\" suite. Those cases are reported as "
                             "skipped, not passed.\n");
        context.addFilter("test-suite-exclude", "font-atlas");
    }

    return finishSkippedCases(context.run());
}
