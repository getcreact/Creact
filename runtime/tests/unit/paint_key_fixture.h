#ifndef CREACT_TESTS_UNIT_PAINT_KEY_FIXTURE_H
#define CREACT_TESTS_UNIT_PAINT_KEY_FIXTURE_H

#include <doctest/doctest.h>

#include "layout_fixture.h"

#include <string>

namespace creact::test {
    struct PaintKeyFixture : LayoutTree {
        creact::PrimitiveNode *with(const std::string &json) { return add(nullptr, json); }
    };

    inline void checkColorEq(const creact::Color &a, const creact::Color &b) {
        CHECK(a.r == doctest::Approx(b.r));
        CHECK(a.g == doctest::Approx(b.g));
        CHECK(a.b == doctest::Approx(b.b));
        CHECK(a.a == doctest::Approx(b.a));
    }
}

#endif
