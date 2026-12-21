#include "paint_draw_fixture.h"

#include "render/backend/draw/draw_list.h"
#include "render/backend/draw/draw_types.h"
#include "render/primitive_node.h"
#include "render/style/color.h"
#include "render/style/paint_effects.h"

#include <doctest/doctest.h>

namespace creact::test {
    TEST_CASE("paint accent color: an accent-filled part takes the nearest accent-color, else the platform's") {
        PaintDrawFixture f;
        PrimitiveNode *control = f.box(R"J({"accentColor":"#ff0000"})J");
        f.box(R"J({"width":10,"height":10,"backgroundColor":"-creact-accent-color"})J", control);
        f.settle();
        const DrawList accented = f.draw();
        REQUIRE(accented.boxes().size() == 1);
        CHECK(accented.boxes()[0].fillR == doctest::Approx(1.0f));
        CHECK(accented.boxes()[0].fillB == doctest::Approx(0.0f));

        f.props(control, R"({"accentColor":null})");
        f.settle();
        const DrawList platform = f.draw();
        REQUIRE(platform.boxes().size() == 1);
        CHECK(platform.boxes()[0].fillR == doctest::Approx(kDefaultAccent.r));
        CHECK(platform.boxes()[0].fillG == doctest::Approx(kDefaultAccent.g));
        CHECK(platform.boxes()[0].fillB == doctest::Approx(kDefaultAccent.b));
    }

    TEST_CASE("paint accent color: the default platform accent is the Windows accent blue, matching the JS fallback") {
        CHECK(kDefaultAccentRgba == 0x0078D4FFu);
        CHECK(kDefaultDarkAccentRgba == 0x4CC2FFFFu);
        const Color fromRgba = Color::fromHex(kDefaultAccentRgba);
        CHECK(fromRgba.r == doctest::Approx(kDefaultAccent.r));
        CHECK(fromRgba.g == doctest::Approx(kDefaultAccent.g));
        CHECK(fromRgba.b == doctest::Approx(kDefaultAccent.b));
        CHECK(fromRgba.a == doctest::Approx(kDefaultAccent.a));
    }

    TEST_CASE("paint accent color: a border in the accent text colour contrasts with the accent") {
        PaintDrawFixture f;
        PrimitiveNode *control = f.box(R"J({"accentColor":"#ffd700"})J");
        f.box(R"J({"width":10,"height":10,"borderWidth":2,"borderColor":"-creact-accent-color-text"})J", control);
        f.settle();
        const DrawList onGold = f.draw();
        REQUIRE_FALSE(onGold.boxes().empty());
        CHECK(onGold.boxes()[0].bordR == doctest::Approx(0.0f));

        f.props(control, R"({"accentColor":"#000080"})");
        f.settle();
        const DrawList onNavy = f.draw();
        REQUIRE_FALSE(onNavy.boxes().empty());
        CHECK(onNavy.boxes()[0].bordR == doctest::Approx(1.0f));
    }
}
