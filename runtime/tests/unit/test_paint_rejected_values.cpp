#include "paint_warning_fixture.h"

#include "diagnostics/log.h"
#include "layout/paint/paint_bits.h"
#include "render/primitive_node.h"

#include <doctest/doctest.h>

#include <limits>

namespace creact::test {
    TEST_CASE("rejected paint values: a bad background resets it and warns") {
        PaintWarningFixture f;
        const PrimitiveNode *n = f.changed(R"({"background":"#ff0000"})", R"J({"background":"url(x.png)"})J");

        CHECK(n->paint.background.a == doctest::Approx(0.0f));
        CHECK(f.log.contains("background: unsupported value"));
    }

    TEST_CASE("rejected paint values: a bad backgroundImage drops the old gradient") {
        PaintWarningFixture f;
        const PrimitiveNode *n = f.changed(R"J({"backgroundImage":"linear-gradient(red, blue)"})J",
                                           R"J({"backgroundImage":"url(x.png)"})J");

        CHECK(n->paint.decor().backgroundGradient.stopCount == 0);
        CHECK(f.log.contains("backgroundImage: unsupported value"));
    }

    TEST_CASE("rejected paint values: input after a gradient is reported, the gradient still draws") {
        PaintWarningFixture f;
        const PrimitiveNode *n = f.with(
            R"J({"background":"linear-gradient(red, blue), linear-gradient(green, white)"})J");

        CHECK(n->paint.decor().backgroundGradient.stopCount == 2);
        CHECK(f.log.contains("only the first gradient"));
    }

    TEST_CASE("rejected paint values: a lone gradient does not warn") {
        PaintWarningFixture f;
        const PrimitiveNode *n = f.with(R"J({"background":"linear-gradient(red, blue)"})J");

        CHECK(n->paint.decor().backgroundGradient.stopCount == 2);
        CHECK(f.log.all().empty());
    }

    TEST_CASE("rejected paint values: box-shadow none clears the shadow without a warning") {
        PaintWarningFixture f;
        const PrimitiveNode *n = f.changed(R"({"boxShadow":"0 2px 4px #000"})", R"({"boxShadow":"none"})");

        CHECK_FALSE(n->paint.decor().boxShadow[0].present);
        CHECK(f.log.all().empty());
    }

    TEST_CASE("rejected paint values: a bad fontSize falls back to the inherited size") {
        PaintWarningFixture f;
        const PrimitiveNode *n = f.changed(R"({"fontSize":22})", R"({"fontSize":"huge"})");

        CHECK(n->paint.fontSize == doctest::Approx(kDefaultFontSize));
        CHECK_FALSE(has(n->paint.explicitMask, PaintBits::FontSize));
        CHECK(f.log.contains("fontSize: unsupported value"));
    }

    TEST_CASE("rejected paint values: a negative blur() is rejected instead of drawn as a positive blur") {
        PaintWarningFixture f;
        const PrimitiveNode *n = f.with(R"J({"filter":"blur(-5px)"})J");

        CHECK_FALSE(n->paint.filters().filter.active());
        CHECK(f.log.contains("filter: unsupported value"));
    }

    TEST_CASE("rejected paint values: a chain with two drop-shadow() keeps the last and warns") {
        diag::resetWarnOnce("filter-drop-shadows");
        PaintWarningFixture f;
        const PrimitiveNode *n = f.with(
            R"J({"filter":"drop-shadow(1px 1px 2px #000) grayscale(1) drop-shadow(3px 3px 4px #000)"})J");

        CHECK(n->paint.decor().filterDropShadow.blur == doctest::Approx(4.0f));
        CHECK(n->paint.filters().filter.hasMatrix);
        CHECK(f.log.contains("only the last drop-shadow()"));
    }

    TEST_CASE("rejected paint values: a scrollY beyond the float range is clamped, not converted out of range") {
        PaintWarningFixture f;
        const PrimitiveNode *n = f.with(R"({"scrollY":1e40})");

        CHECK(n->layout.scrollY == std::numeric_limits<float>::max());
    }

    TEST_CASE("rejected paint values: a color in backgroundImage leaves the background color alone") {
        PaintWarningFixture f;
        const PrimitiveNode *n = f.changed(R"({"backgroundColor":"#00ff00"})", R"({"backgroundImage":"#ff0000"})");

        CHECK(n->paint.background.r == doctest::Approx(0.0f));
        CHECK(n->paint.background.g == doctest::Approx(1.0f));
        CHECK(f.log.contains("backgroundImage: a color is not an image"));
    }

    TEST_CASE("rejected paint values: an unreadable zIndex resets it to 0 and warns") {
        PaintWarningFixture f;
        const PrimitiveNode *n = f.changed(R"({"zIndex":3})", R"({"zIndex":"top"})");

        CHECK(n->paint.zIndex == 0);
        CHECK(f.log.contains("zIndex: unsupported value"));
    }

    TEST_CASE("rejected paint values: zIndex auto resets it to 0 without a warning") {
        PaintWarningFixture f;
        const PrimitiveNode *n = f.changed(R"({"zIndex":3})", R"({"zIndex":"auto"})");

        CHECK(n->paint.zIndex == 0);
        CHECK_FALSE(f.log.contains("zIndex"));
    }

    TEST_CASE("rejected paint values: an unreadable letterSpacing resets it to 0 and warns") {
        PaintWarningFixture f;
        const PrimitiveNode *n = f.changed(R"({"letterSpacing":2})", R"({"letterSpacing":"wide"})");

        CHECK(n->paint.letterSpacing == doctest::Approx(0.0f));
        CHECK(f.log.contains("letterSpacing: unsupported value"));
    }
}
