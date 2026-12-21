#include <doctest/doctest.h>

#include "compositing_fixtures.h"
#include "layer_draw_fixture.h"
#include "paint_key_fixture.h"

#include "render/backend/draw/draw_list.h"
#include "render/backend/draw/layer_groups.h"

#include <cstddef>

namespace creact::test {
    namespace {
        PrimitiveNode *fadedNest(PaintKeyFixture &f, size_t depth) {
            PrimitiveNode *parent = f.root;
            for (size_t i = 0; i < depth; ++i) parent = f.add(parent, R"J({"width":100,"height":100,"opacity":0.5})J");

            return parent;
        }
    }

    TEST_CASE("draw layer groups: a faded group holding only a backdrop keeps its layer, sized to the backdrop") {
        PaintKeyFixture f;
        PrimitiveNode *group = f.add(f.root, R"J({"width":200,"height":100,"opacity":0.5})J");
        f.add(group, R"J({"position":"absolute","left":20,"top":10,"width":80,"height":40,)J"
                     R"J("backdropFilter":"blur(4px)"})J");
        f.settle();
        const DrawList list = buildLayeredList(f.root);

        CHECK(countKind(list, DrawKind::Backdrop) == 1);
        REQUIRE(countKind(list, DrawKind::BeginLayer) == 2);
        const DrawCmd &groupBegin = list.commands()[1];
        REQUIRE(groupBegin.kind == DrawKind::BeginLayer);
        CHECK(groupBegin.clip.x <= 20.0f);
        CHECK(groupBegin.clip.x + groupBegin.clip.w >= 100.0f);
    }

    TEST_CASE("draw layer groups: nesting deeper than the layer limit folds the opacity into the drawing") {
        PaintKeyFixture f;
        PrimitiveNode *inner = fadedNest(f, LayerGroups::kMaxNestedLayers + 2);
        f.add(inner, R"J({"width":50,"height":50,"backgroundColor":"#ff0000"})J");
        f.add(inner, R"J({"width":50,"height":50,"backgroundColor":"#00ff00"})J");
        f.settle();
        const DrawList list = buildLayeredList(f.root);

        CHECK(countKind(list, DrawKind::BeginLayer) == LayerGroups::kMaxNestedLayers);
        REQUIRE(list.boxes().size() == 2);
        CHECK(list.boxes()[0].fillA == doctest::Approx(0.25f));
    }

    TEST_CASE("draw layer groups: nesting up to the layer limit gives every group its own layer") {
        PaintKeyFixture f;
        PrimitiveNode *inner = fadedNest(f, LayerGroups::kMaxNestedLayers);
        f.add(inner, R"J({"width":50,"height":50,"backgroundColor":"#ff0000"})J");
        f.add(inner, R"J({"width":50,"height":50,"backgroundColor":"#00ff00"})J");
        f.settle();
        const DrawList list = buildLayeredList(f.root);

        CHECK(countKind(list, DrawKind::BeginLayer) == LayerGroups::kMaxNestedLayers);
        REQUIRE(list.boxes().size() == 2);
        CHECK(list.boxes()[0].fillA == doctest::Approx(1.0f));
    }

    TEST_CASE("draw layer groups: multiply inside a layer blends in the shader against that layer, without a root layer") {
        PaintKeyFixture f;
        PrimitiveNode *group = f.add(f.root, R"J({"width":100,"height":100,"opacity":0.5})J");
        f.add(group, R"J({"width":50,"height":50,"backgroundColor":"#ff0000"})J");
        f.add(group, R"J({"width":50,"height":50,"backgroundColor":"#00ff00","mixBlendMode":"multiply"})J");
        f.settle();
        const DrawList list = buildLayeredList(f.root);

        REQUIRE(list.effects().size() == 1);
        CHECK(list.effects()[0].overLayer);
        CHECK(list.effects()[0].readsBackdrop());
        CHECK(countKind(list, DrawKind::BeginLayer) == 2);
    }

    TEST_CASE("draw layer groups: multiply at the top level keeps the fixed-function blend") {
        PaintKeyFixture f;
        f.add(f.root, R"J({"width":50,"height":50,"backgroundColor":"#00ff00","mixBlendMode":"multiply"})J");
        f.settle();
        const DrawList list = buildLayeredList(f.root);

        REQUIRE(list.effects().size() == 1);
        CHECK_FALSE(list.effects()[0].overLayer);
        CHECK_FALSE(list.effects()[0].readsBackdrop());
    }

    TEST_CASE("draw layer groups: a multiplied image inside a layer leaves the fixed-function fast path") {
        PaintKeyFixture f;
        PrimitiveNode *group = f.add(f.root, R"J({"width":100,"height":100,"opacity":0.5})J");
        f.add(group, R"J({"width":50,"height":50,"backgroundColor":"#ff0000"})J");
        f.add(group, R"J({"width":50,"height":50,"imageAsset":"a.png","mixBlendMode":"multiply"})J",
              PrimitiveType::Image);
        f.settle();
        const DrawList list = buildLayeredList(f.root);

        REQUIRE(list.effects().size() == 1);
        CHECK(list.effects()[0].blend == BlendMode::Multiply);
    }

    TEST_CASE("draw layer groups: a blended sprite with children composites as one layer so the children blend too") {
        PaintKeyFixture f;
        PrimitiveNode *sprite = f.add(f.root,
                                      R"J({"width":50,"height":50,"imageAsset":"a.png","mixBlendMode":"screen"})J",
                                      PrimitiveType::Sprite);
        f.add(sprite, R"J({"width":20,"height":20,"backgroundColor":"#ff0000"})J");
        f.settle();
        const DrawList list = buildLayeredList(f.root);

        REQUIRE(list.effects().size() == 1);
        CHECK(list.effects()[0].blend == BlendMode::Screen);
    }

    TEST_CASE("draw layer groups: a blended svg with a background composites as one layer, a bare one blends directly") {
        PaintKeyFixture f;
        f.add(f.root, R"J({"width":50,"height":50,"backgroundColor":"#ff0000","mixBlendMode":"screen"})J",
              PrimitiveType::Svg);
        f.settle();
        CHECK(buildLayeredList(f.root).effects().size() == 1);

        PaintKeyFixture bare;
        bare.add(bare.root, R"J({"width":50,"height":50,"mixBlendMode":"screen"})J", PrimitiveType::Svg);
        bare.settle();
        CHECK(buildLayeredList(bare.root).effects().empty());
    }

    TEST_CASE("draw layer groups: a layer reaches past its content by the halo of a blurred image shadow") {
        PaintKeyFixture f;
        PrimitiveNode *group = f.add(f.root, R"J({"position":"absolute","left":100,"top":100,"width":100,)J"
                                             R"J("height":100,"opacity":0.5})J");
        f.add(group, R"J({"width":50,"height":50,"imageAsset":"a.png","filter":"drop-shadow(0 0 20px #000)"})J",
              PrimitiveType::Image);
        f.add(group, R"J({"width":50,"height":50,"backgroundColor":"#ff0000"})J");
        f.settle();
        const DrawList list = buildLayeredList(f.root);

        REQUIRE(countKind(list, DrawKind::ImageShadow) == 1);
        REQUIRE(list.commands().front().kind == DrawKind::BeginLayer);
        CHECK(list.commands().front().clip.x <= 100.0f - 1.5f * 20.0f);
    }
}
