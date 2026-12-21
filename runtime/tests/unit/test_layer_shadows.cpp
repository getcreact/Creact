#include <doctest/doctest.h>

#include "compositing_fixtures.h"
#include "layer_draw_fixture.h"
#include "paint_key_fixture.h"

#include "render/backend/draw/draw_list.h"

#include <string>

namespace creact::test {
    namespace {
        void addShadowedCard(PaintKeyFixture &f, const std::string &style) {
            PrimitiveNode *card = f.add(f.root, R"J({"position":"absolute","left":100,"top":100,"width":100,)J"
                                                R"J("height":100,"filter":"drop-shadow(10px 20px 8px #000)")J" +
                                                    style + "}");
            f.add(card, R"J({"width":50,"height":50,"backgroundColor":"#ff0000"})J");
            f.settle();
        }
    }

    TEST_CASE("layer shadows: a drop-shadow on a box with children is built from its layer, not from the box") {
        PaintKeyFixture f;
        addShadowedCard(f, "");
        const DrawList list = buildLayeredList(f.root);

        REQUIRE(list.effects().size() == 1);
        const LayerShadow &shadow = list.effects()[0].shadow;
        CHECK(shadow.present);
        CHECK(shadow.dx == doctest::Approx(10.0f));
        CHECK(shadow.dy == doctest::Approx(20.0f));
        CHECK(shadow.sigma == doctest::Approx(4.0f));
        CHECK(shadow.color[3] == doctest::Approx(1.0f));
        CHECK(list.boxes().size() == 1);
        REQUIRE(list.commands().front().kind == DrawKind::BeginLayer);
        const ClipRect &bounds = list.commands().front().clip;
        CHECK(bounds.x + bounds.w >= 150.0f + 10.0f + 12.0f);
        CHECK(bounds.y + bounds.h >= 150.0f + 20.0f + 12.0f);
    }

    TEST_CASE("layer shadows: a layer's drop-shadow offset and blur follow the element's transform") {
        PaintKeyFixture f;
        addShadowedCard(f, R"J(,"transform":"scale(2)")J");
        const DrawList list = buildLayeredList(f.root);

        REQUIRE(list.effects().size() == 1);
        CHECK(list.effects()[0].shadow.dx == doctest::Approx(20.0f));
        CHECK(list.effects()[0].shadow.dy == doctest::Approx(40.0f));
        CHECK(list.effects()[0].shadow.sigma == doctest::Approx(8.0f));
    }

    TEST_CASE("layer shadows: a childless box keeps its box-shaped drop-shadow, without a layer") {
        PaintKeyFixture f;
        f.add(f.root, R"J({"width":100,"height":100,"backgroundColor":"#ffffff",)J"
                      R"J("filter":"drop-shadow(10px 20px 8px #000)"})J");
        f.settle();
        const DrawList list = buildLayeredList(f.root);

        CHECK(countKind(list, DrawKind::BeginLayer) == 0);
        CHECK(list.effects().empty());
        CHECK(list.boxes().size() == 2);
    }

    TEST_CASE("layer shadows: without offscreen layers a box with children falls back to the box-shaped drop-shadow") {
        PaintKeyFixture f;
        addShadowedCard(f, "");
        const DrawList list = buildLayeredList(f.root, DrawFeatures{.layers = false, .effects = false});

        CHECK(countKind(list, DrawKind::BeginLayer) == 0);
        CHECK(list.boxes().size() == 2);
    }

    TEST_CASE("layer shadows: a blur in the filter list widens the layer's drop-shadow, in either order") {
        PaintKeyFixture first;
        first.add(first.root, R"J({"width":100,"height":100,"backgroundColor":"#ffffff",)J"
                              R"J("filter":"blur(3px) drop-shadow(0 0 8px #000)"})J");
        first.settle();
        PaintKeyFixture last;
        last.add(last.root, R"J({"width":100,"height":100,"backgroundColor":"#ffffff",)J"
                            R"J("filter":"drop-shadow(0 0 8px #000) blur(3px)"})J");
        last.settle();

        for (PaintKeyFixture *f: {&first, &last}) {
            const DrawList list = buildLayeredList(f->root);
            REQUIRE(list.effects().size() == 1);
            CHECK(list.effects()[0].shadow.sigma == doctest::Approx(5.0f));
            CHECK(list.boxes().size() == 1);
        }
    }

    TEST_CASE("layer shadows: only filter functions after drop-shadow() recolour the layer's shadow") {
        const auto shadowFiltered = [](const char *filter) {
            PaintKeyFixture f;
            PrimitiveNode *card = f.add(f.root,
                                        std::string(R"J({"width":100,"height":100,"filter":")J") + filter + "\"}");
            f.add(card, R"J({"width":50,"height":50,"backgroundColor":"#ff0000"})J");
            f.settle();
            const DrawList list = buildLayeredList(f.root);
            REQUIRE(list.effects().size() == 1);

            return list.effects()[0].shadow.filtered;
        };

        CHECK(shadowFiltered("drop-shadow(0 0 0 #f00) grayscale(1)"));
        CHECK_FALSE(shadowFiltered("grayscale(1) drop-shadow(0 0 0 #f00)"));
    }
}
