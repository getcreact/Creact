#include "paint_draw_fixture.h"

#include "render/backend/draw/draw_list.h"
#include "render/backend/draw/draw_types.h"
#include "render/backend/draw/instance_bounds.h"
#include "render/primitive_node.h"
#include "render/style/shadow_parser.h"

#include <doctest/doctest.h>

#include <string>

namespace creact::test {
    namespace {
        std::string shadowListOf(int count) {
            std::string list;
            for (int i = 0; i < count; ++i) list += (i ? ", " : "") + std::to_string(i) + "px 0px 0px 0px #000000";

            return list;
        }
    }

    TEST_CASE("paint shadows: inset shadows parse and paint inside the padding box") {
        PaintDrawFixture f;
        PrimitiveNode *n = f.box(R"J({"width":100,"height":60,"backgroundColor":"#ffffff","borderWidth":2,)J"
                                 R"J("borderColor":"#000000","borderRadius":12,)J"
                                 R"J("boxShadow":"inset 0px 2px 4px 1px #000000, 0px 4px 8px 2px #000000"})J");
        f.settle();
        CHECK(n->paint.decor().boxShadow[0].inset);
        CHECK_FALSE(n->paint.decor().boxShadow[1].inset);
        const DrawList list = f.draw();
        const BoxInstance *inset = boxWithMode(list, kInsetShadowMode);
        REQUIRE(inset);
        CHECK(inset->x == doctest::Approx(n->layout.x + 2.0f));
        CHECK(inset->w == doctest::Approx(n->layout.w - 4.0f));
        CHECK(inset->radTL == doctest::Approx(10.0f));
        CHECK(inset->gradDirY == doctest::Approx(2.0f));
        CHECK(inset->gradStop0 == doctest::Approx(1.0f));
        CHECK(inset->gradStop1 == doctest::Approx(4.0f));
        const BoxInstance *outer = boxWithMode(list, kOuterShadowMode);
        REQUIRE(outer);
        CHECK(outer->w == doctest::Approx(n->layout.w + 4.0f));
        CHECK(outer->radTL == doctest::Approx(14.0f));
        CHECK(outer->blur == doctest::Approx(8.0f));
        CHECK(outer < inset);
    }

    TEST_CASE("paint shadows: a shadow list keeps all eight layers") {
        ShadowSpec specs[kMaxShadows];
        CHECK(parseShadowList(shadowListOf(8), specs) == 8);
    }

    TEST_CASE("paint shadows: a box with only a shadow still paints the shadow") {
        PaintDrawFixture f;
        f.box(R"J({"width":50,"height":50,"boxShadow":"0px 0px 10px 0px #000000"})J");
        f.settle();
        CHECK(boxWithMode(f.draw(), kOuterShadowMode) != nullptr);
    }

    TEST_CASE("paint shadows: a drop-shadow filter still draws next to box-shadows, behind them") {
        PaintDrawFixture f;
        f.box(R"J({"width":100,"height":60,"backgroundColor":"#ffffff","boxShadow":"0 2px 4px #000",)J"
              R"J("filter":"drop-shadow(0 8px 16px #000)"})J");
        f.settle();
        const DrawList list = f.draw();

        REQUIRE(list.boxes().size() == 3);
        CHECK(list.boxes()[0].y == doctest::Approx(8.0f));
        CHECK(list.boxes()[1].y == doctest::Approx(2.0f));
    }

    TEST_CASE("paint shadows: drop-shadow casts a box shadow only from a box that paints a surface") {
        PaintDrawFixture bare;
        bare.box(R"J({"width":50,"height":50,"filter":"drop-shadow(0px 2px 4px #000000)"})J");
        bare.settle();
        CHECK(boxWithMode(bare.draw(), kOuterShadowMode) == nullptr);

        PaintDrawFixture filled;
        filled.box(
            R"J({"width":50,"height":50,"backgroundColor":"#ffffff","filter":"drop-shadow(0px 2px 4px #000000)"})J");
        filled.settle();
        CHECK(boxWithMode(filled.draw(), kOuterShadowMode) != nullptr);
    }

    TEST_CASE("paint shadows: the bounds of a blurred shadow reach 3 sigma") {
        BoxInstance b{};
        b.w = 10.0f;
        b.h = 10.0f;
        b.tfm00 = b.tfm11 = 1.0f;
        b.blur = 8.0f;
        const AffineBounds bounds = instanceScreenBounds(b);
        CHECK(bounds.x0 == doctest::Approx(-12.0f));
    }
}
