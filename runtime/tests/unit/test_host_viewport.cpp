#include "bundle_host_fixture.h"
#include "creact/creact.h"
#include "creact/creact.hpp"
#include "event_builders.h"
#include "memory_host.h"

#include <doctest/doctest.h>

#include <cmath>
#include <limits>
#include <string>
#include <string_view>

namespace creact::test {
    namespace {
        bool viewportHas(BundleHost &h, std::string_view field) {
            return viewportAfter(h.host, h.router).find(field) != std::string::npos;
        }

        bool lastErrorMentions(const creact::Host &host, std::string_view text) {
            return std::string(host.lastError()).find(text) != std::string::npos;
        }
    }

    TEST_CASE("host viewport: window events leave the logical size to the embedder") {
        BundleHost h(kViewportBundle);

        h.host.handleEvent(bareEvent(CREACT_EVENT_WINDOW_RESIZED));
        h.host.handleEvent(bareEvent(CREACT_EVENT_WINDOW_SCALE_CHANGED));
        CHECK(viewportHas(h, "\"width\":320,\"height\":240"));

        h.host.resize(640, 480, 2.0f);
        CHECK(viewportHas(h, "\"width\":640,\"height\":480"));
    }

    TEST_CASE("host viewport: safe-area insets reach JS in logical units") {
        BundleHost h(kViewportBundle, 2.0f);
        CHECK(viewportHas(h, "\"top\":0"));

        h.host.setSafeArea(88.0f, 0.0f, 68.0f, 0.0f);

        const std::string viewport = viewportAfter(h.host, h.router);
        CHECK(viewport.find("\"top\":44") != std::string::npos);
        CHECK(viewport.find("\"bottom\":34") != std::string::npos);
        CHECK(viewport.find("\"left\":0") != std::string::npos);
    }

    TEST_CASE("host viewport: safe-area insets set through the C API reach the same viewport") {
        BundleHost h(kViewportBundle);

        creact_host_set_safe_area(h.host.raw(), 0.0f, 12.0f, 0.0f, 0.0f);
        creact_host_set_safe_area(nullptr, 1.0f, 1.0f, 1.0f, 1.0f);

        CHECK(viewportHas(h, "\"right\":12"));
    }

    TEST_CASE("host viewport: a non-finite safe-area inset reaches JS as 0 and later viewport updates still arrive") {
        BundleHost h(kViewportBundle);

        h.host.setSafeArea(std::nanf(""), std::numeric_limits<float>::infinity(), 8.0f, 0.0f);
        h.host.setColorScheme(CREACT_COLOR_SCHEME_DARK);

        const std::string viewport = viewportAfter(h.host, h.router);
        CHECK(viewport.find("\"colorScheme\":\"dark\"") != std::string::npos);
        CHECK(viewport.find("\"top\":0") != std::string::npos);
        CHECK(viewport.find("\"right\":0") != std::string::npos);
        CHECK(viewport.find("\"bottom\":8") != std::string::npos);
    }

    TEST_CASE("host viewport: the soft keyboard inset reaches JS in logical units, from C++ and C") {
        BundleHost h(kViewportBundle, 2.0f);
        CHECK(viewportHas(h, "\"softKeyboardInset\":0"));

        h.host.setSoftKeyboardInset(500.0f);
        CHECK(viewportHas(h, "\"softKeyboardInset\":250"));

        creact_host_set_soft_keyboard_inset(h.host.raw(), 0.0f);
        creact_host_set_soft_keyboard_inset(nullptr, 9.0f);
        CHECK(viewportHas(h, "\"softKeyboardInset\":0"));
    }

    TEST_CASE("host viewport: an invalid soft keyboard inset is reported and the last one stays") {
        BundleHost h(kViewportBundle);

        h.host.setSoftKeyboardInset(120.0f);
        h.host.setSoftKeyboardInset(-1.0f);
        CHECK(lastErrorMentions(h.host, "creact_host_set_soft_keyboard_inset: invalid inset"));

        h.host.setSoftKeyboardInset(std::nanf(""));
        CHECK(viewportHas(h, "\"softKeyboardInset\":120"));
    }

    TEST_CASE("host viewport: the color scheme reaches JS and starts light") {
        BundleHost h(kViewportBundle);
        CHECK(viewportHas(h, "\"colorScheme\":\"light\""));

        h.host.setColorScheme(CREACT_COLOR_SCHEME_DARK);

        CHECK(viewportHas(h, "\"colorScheme\":\"dark\""));
    }

    TEST_CASE("host viewport: an unknown color scheme from C is rejected into lastError") {
        BundleHost h(kViewportBundle);

        creact_host_set_color_scheme(h.host.raw(), CREACT_COLOR_SCHEME_DARK);
        creact_host_set_color_scheme(h.host.raw(), 7);
        creact_host_set_color_scheme(nullptr, CREACT_COLOR_SCHEME_LIGHT);

        CHECK(viewportHas(h, "\"colorScheme\":\"dark\""));
        CHECK(lastErrorMentions(h.host, "creact_host_set_color_scheme"));
    }
}
