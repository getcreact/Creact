#include "compositing_fixtures.h"
#include "paint_draw_fixture.h"

#include "render/backend/draw/draw_list.h"
#include "render/backend/draw/draw_types.h"
#include "render/primitive_node.h"
#include "render/style/blend_mode.h"

#include <doctest/doctest.h>

#include <optional>
#include <string>

namespace creact::test {
    TEST_CASE("paint blending: every CSS blend mode parses and prints back under its own name") {
        for (const char *name:
             {"normal", "multiply", "screen", "overlay", "darken", "lighten", "color-dodge", "color-burn", "hard-light",
              "soft-light", "difference", "exclusion", "hue", "saturation", "color", "luminosity", "plus-lighter"}) {
            CAPTURE(name);
            const std::optional<BlendMode> mode = parseBlendMode(name);
            REQUIRE(mode);
            CHECK(std::string(blendModeName(*mode)) == name);
        }
    }

    TEST_CASE("paint blending: a mode without fixed-function blending composites through the backdrop") {
        PaintDrawFixture f;
        f.box(R"J({"width":50,"height":50,"backgroundColor":"#ff0000","mixBlendMode":"difference"})J");
        f.settle();
        const DrawList list = f.draw();
        REQUIRE(list.effects().size() == 1);
        CHECK(list.effects()[0].blend == BlendMode::Difference);
        CHECK(list.effects()[0].readsBackdrop());
        CHECK(list.commands().front().kind == DrawKind::BeginLayer);
    }

    TEST_CASE("paint blending: an image in screen mode still blends in fixed function, without a layer") {
        PaintDrawFixture f;
        f.add(f.root, R"J({"width":50,"height":50,"imageAsset":"a.png","mixBlendMode":"screen"})J",
              PrimitiveType::Image);
        f.settle();
        const DrawList list = f.draw();
        CHECK(list.effects().empty());
        REQUIRE(countKind(list, DrawKind::Image) == 1);
        const DrawCmd *image = firstOfKind(list, DrawKind::Image);
        REQUIRE(image);
        CHECK(image->blend == BlendMode::Screen);
    }

    TEST_CASE("paint blending: isolation isolate groups the subtree in a layer") {
        PaintDrawFixture f;
        PrimitiveNode *group = f.box(R"J({"width":100,"height":100,"isolation":"isolate"})J");
        f.box(R"J({"width":50,"height":50,"backgroundColor":"#ff0000"})J", group);
        f.box(R"J({"width":50,"height":50,"backgroundColor":"#00ff00","mixBlendMode":"multiply"})J", group);
        f.settle();
        const DrawList list = f.draw();
        CHECK(list.effects().size() == 2);
        CHECK(countKind(list, DrawKind::BeginLayer) == 2);
    }
}
