#include "compositing_fixtures.h"
#include "paint_draw_fixture.h"

#include "render/backend/draw/draw_list.h"
#include "render/backend/draw/draw_target.h"
#include "render/backend/draw/draw_types.h"
#include "render/style/paint_effects.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <span>

namespace creact::test {
    namespace {
        const DrawCmd *lastOfKind(const DrawList &list, DrawKind kind) {
            const DrawCmd *last = nullptr;
            for (const DrawCmd &c: list.commands()) {
                if (c.kind == kind) last = &c;
            }

            return last;
        }

        bool everyLayerEndsWithEffect(const DrawList &list, int effect) {
            const std::span<const DrawCmd> commands = list.commands();

            return std::all_of(commands.begin(), commands.end(), [effect](const DrawCmd &c) {
                return c.kind != DrawKind::EndLayer || c.effect == effect;
            });
        }
    }

    TEST_CASE("paint filters: colour functions compose into one matrix, blurs add in quadrature") {
        FilterSpec f;
        REQUIRE(parseFilterList("blur(3px) grayscale(1) blur(4px)", &f));
        CHECK(f.blur == doctest::Approx(5.0f));
        CHECK(f.hasMatrix);
        CHECK(f.matrix[0] == doctest::Approx(0.2126f));
        CHECK(f.matrix[1] == doctest::Approx(0.7152f));

        REQUIRE(parseFilterList("invert(1) invert(1)", &f));
        CHECK_FALSE(f.hasMatrix);
        REQUIRE(parseFilterList("brightness(0.5) contrast(200%) opacity(50%) saturate(2) sepia(0.3) hue-rotate(90deg)",
                                &f));
        CHECK(f.hasMatrix);
        CHECK(f.matrix[18] == doctest::Approx(0.5f));
        CHECK_FALSE(parseFilterList("url(#x)", &f));
        REQUIRE(parseFilterList("drop-shadow(1px 1px 2px #000000)", &f));
        CHECK_FALSE(f.active());
    }

    TEST_CASE("paint filters: a function after drop-shadow() filters the shadow too, one before it does not") {
        FilterChain after;
        REQUIRE(parseFilterChain("drop-shadow(1px 1px 2px #000) grayscale(1)", &after));
        CHECK(after.filtersShadow);

        FilterChain before;
        REQUIRE(parseFilterChain("blur(2px) grayscale(1) drop-shadow(1px 1px 2px #000)", &before));
        CHECK_FALSE(before.filtersShadow);
    }

    TEST_CASE("paint filters: blur and grayscale composite the subtree through an effect layer grown by 3 sigma") {
        PaintDrawFixture f;
        f.box(R"J({"position":"absolute","left":100,"top":100,"width":50,"height":50,"backgroundColor":"#ff0000",)J"
              R"J("filter":"blur(4px) grayscale(1)"})J");
        f.settle();
        const DrawList list = f.draw();
        REQUIRE(list.effects().size() == 1);
        const LayerEffect &e = list.effects()[0];
        CHECK(e.blur == doctest::Approx(4.0f));
        CHECK(e.colorMatrix);

        CHECK(everyLayerEndsWithEffect(list, 0));
        const DrawCmd *begin = lastOfKind(list, DrawKind::BeginLayer);
        REQUIRE(begin);
        CHECK(begin->clip.x <= 100.0f - 12.0f);
        CHECK(begin->clip.w >= 50.0f + 24.0f);
    }

    TEST_CASE("paint filters: without offscreen layers the effects are skipped, plain drawing stays") {
        PaintDrawFixture f;
        f.box(R"J({"width":50,"height":50,"backgroundColor":"#ff0000","filter":"blur(4px)"})J");
        f.settle();
        DrawFeatures noLayers;
        noLayers.layers = false;
        noLayers.effects = false;
        const DrawList list = f.draw(noLayers);
        CHECK(list.effects().empty());
        CHECK(list.boxes().size() == 1);
    }

    TEST_CASE("paint filters: a backdrop filter draws first inside a root layer, masked by the border box") {
        PaintDrawFixture f;
        f.box(R"J({"width":400,"height":300,"backgroundColor":"#336699"})J");
        f.box(R"J({"position":"absolute","left":20,"top":30,"width":100,"height":60,"borderRadius":12,)J"
              R"J("backgroundColor":"#ffffff40","backdropFilter":"blur(10px) saturate(1.8)"})J");
        f.settle();
        const DrawList list = f.draw();
        REQUIRE(countKind(list, DrawKind::Backdrop) == 1);
        CHECK(list.commands().front().kind == DrawKind::BeginLayer);
        CHECK(list.commands().back().kind == DrawKind::EndLayer);

        const DrawCmd *backdrop = firstOfKind(list, DrawKind::Backdrop);
        REQUIRE(backdrop);
        const LayerEffect &e = list.effects()[backdrop->effect];
        CHECK(e.blur == doctest::Approx(10.0f));
        CHECK(e.colorMatrix);
        CHECK(e.mask.kind == MaskKind::RoundedRect);
        CHECK(e.mask.radii[0] == doctest::Approx(12.0f));
        CHECK(e.mask.half[0] == doctest::Approx(50.0f));
        CHECK(e.mask.toLocal[4] == doctest::Approx(-70.0f));
        CHECK(e.mask.toLocal[5] == doctest::Approx(-60.0f));
        CHECK(backdrop->clip.x == doctest::Approx(20.0f));
        CHECK(backdrop->clip.w == doctest::Approx(100.0f));
    }
}
