#include "host/host_web_platform.h"

#include <doctest/doctest.h>

namespace creact::test {
    TEST_CASE("host web platform: http, https and mailto links open in the browser in any letter case") {
        CHECK(opensInBrowser("https://x"));
        CHECK(opensInBrowser("HTTP://x"));
        CHECK(opensInBrowser("mailto:a@b"));
    }

    TEST_CASE("host web platform: links a browser would never launch are refused") {
        CHECK_FALSE(opensInBrowser("file:///c:/x.exe"));
        CHECK_FALSE(opensInBrowser("javascript:alert(1)"));
        CHECK_FALSE(opensInBrowser(R"(\\server\share\x.exe)"));
        CHECK_FALSE(opensInBrowser(R"(C:\Windows\System32\calc.exe)"));
        CHECK_FALSE(opensInBrowser(""));
        CHECK_FALSE(opensInBrowser("https"));
        CHECK_FALSE(opensInBrowser("httpsx://x"));
        CHECK_FALSE(opensInBrowser("ms-settings:"));
    }
}
