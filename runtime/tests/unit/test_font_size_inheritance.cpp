#include "paint_key_fixture.h"

#include "layout/paint/paint_bits.h"
#include "render/primitive_node.h"

#include "creact/creact.hpp"

#include <doctest/doctest.h>

namespace creact::test {
    TEST_CASE("font size inheritance: a percentage scales the parent's computed size") {
        PaintKeyFixture f;
        auto *parent = f.with(R"({"fontSize":20})");
        auto *child = f.with(R"({"fontSize":"150%"})");
        auto *grandchild = f.with(R"({"fontSize":"200%"})");
        f.layout.appendChild(parent, child);
        f.layout.appendChild(child, grandchild);

        f.layout.resolveInheritance(parent);
        CHECK(child->paint.fontSize == doctest::Approx(30.0f));
        CHECK(grandchild->paint.fontSize == doctest::Approx(60.0f));
        CHECK(has(child->paint.explicitMask, PaintBits::FontSize));
    }

    TEST_CASE("font size inheritance: a relative size follows its parent when the parent changes") {
        PaintKeyFixture f;
        auto *parent = f.with(R"({"fontSize":20})");
        auto *child = f.with(R"({"fontSize":"50%"})");
        f.layout.appendChild(parent, child);
        f.layout.resolveInheritance(parent);
        REQUIRE(child->paint.fontSize == doctest::Approx(10.0f));

        f.props(parent, R"({"fontSize":40})");
        f.layout.resolveInheritance(parent);

        CHECK(child->paint.fontSize == doctest::Approx(20.0f));
    }

    TEST_CASE("font size inheritance: a calc size adds pixels to a share of the parent's size") {
        PaintKeyFixture f;
        auto *parent = f.with(R"({"fontSize":20})");
        auto *child = f.with(R"J({"fontSize":"calc(50% + 4px)"})J");
        f.layout.appendChild(parent, child);
        f.layout.resolveInheritance(parent);

        CHECK(child->paint.fontSize == doctest::Approx(14.0f));
    }

    TEST_CASE("font size inheritance: a relative size at the root scales the default size") {
        PaintKeyFixture f;
        auto *root = f.with(R"({"fontSize":"200%"})");
        f.layout.resolveInheritance(root);

        CHECK(root->paint.fontSize == doctest::Approx(2.0f * kDefaultFontSize));
    }

    TEST_CASE("font size inheritance: an absolute size replaces an earlier relative one") {
        PaintKeyFixture f;
        auto *parent = f.with(R"({"fontSize":20})");
        auto *child = f.with(R"({"fontSize":"200%"})");
        f.layout.appendChild(parent, child);
        f.layout.resolveInheritance(parent);
        REQUIRE(child->paint.fontSize == doctest::Approx(40.0f));

        f.props(child, R"({"fontSize":12})");
        f.layout.resolveInheritance(parent);

        CHECK(child->paint.fontSize == doctest::Approx(12.0f));
    }

    TEST_CASE("font size inheritance: the platform text scale applies once to px and default sizes") {
        PaintKeyFixture f;
        PlatformConventions conventions;
        conventions.textScale = 1.5f;
        f.layout.setConventions(&conventions);

        auto *root = f.with(R"({})");
        auto *px = f.with(R"({"fontSize":20})");
        auto *relative = f.with(R"({"fontSize":"50%"})");
        auto *inherited = f.with(R"({})");
        f.layout.appendChild(root, px);
        f.layout.appendChild(px, relative);
        f.layout.appendChild(relative, inherited);

        f.layout.resolveInheritance(root);
        CHECK(root->paint.fontSize == doctest::Approx(24.0f));
        CHECK(px->paint.fontSize == doctest::Approx(30.0f));
        CHECK(relative->paint.fontSize == doctest::Approx(15.0f));
        CHECK(inherited->paint.fontSize == doctest::Approx(15.0f));

        conventions.textScale = 1.0f;
        f.layout.resolveInheritance(root);
        CHECK(root->paint.fontSize == doctest::Approx(16.0f));
        CHECK(px->paint.fontSize == doctest::Approx(20.0f));
        CHECK(relative->paint.fontSize == doctest::Approx(10.0f));
    }
}
