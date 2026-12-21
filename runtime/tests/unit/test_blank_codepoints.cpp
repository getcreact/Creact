#include "render/backend/text/blank_codepoints.h"

#include <doctest/doctest.h>

#include <cstdint>
#include <initializer_list>

namespace creact::test {
    TEST_CASE("blank codepoints: spaces, joiners, selectors and tags render blank by design") {
        for (const uint32_t cp: {0x20u, 0x09u, 0xA0u, 0x200Du, 0x2060u, 0x3000u, 0xFE0Fu, 0xFEFFu, 0xE0041u}) {
            CAPTURE(cp);
            CHECK(rendersBlank(cp));
        }
    }

    TEST_CASE("blank codepoints: punctuation, letters and symbols do not render blank") {
        for (const uint32_t cp: {0x21u, 0x41u, 0xA1u, 0x2010u, 0x263Au, 0x1F600u, 0xE1000u}) {
            CAPTURE(cp);
            CHECK_FALSE(rendersBlank(cp));
        }
    }
}
