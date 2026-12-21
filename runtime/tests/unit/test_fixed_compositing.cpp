#include <doctest/doctest.h>

#include "compositing_fixtures.h"
#include "fixed_draw_fixture.h"
#include "layout_fixture.h"

#include "layout/sticky.h"
#include "render/backend/draw/draw_list.h"

namespace creact::test {
    TEST_CASE("fixed compositing: a fixed child of a faded group inside a clip is composited past that clip") {
        LayoutTree f;
        auto *clipper = f.add(f.root, R"({"width":100,"height":100,"overflow":"hidden"})");
        auto *faded = f.add(clipper, R"({"width":100,"height":100,"opacity":0.5})");
        auto *inside = f.add(faded, R"({"width":50,"height":50})");
        auto *fixed = f.add(faded, R"({"position":"fixed","top":150,"left":200,"width":40,"height":40})");
        fill(inside, 0.0f, 1.0f, 0.0f);
        fill(fixed, 1.0f, 0.0f, 0.0f);
        f.settle();
        REQUIRE(isFixedPosition(fixed));

        const DrawList list = drawnFrame(f.root);

        const DrawCmd *layer = firstOfKind(list, DrawKind::BeginLayer);
        REQUIRE(layer);
        CHECK(layer->clip.x + layer->clip.w >= 240.0f);
        CHECK(layer->clip.y + layer->clip.h >= 190.0f);
        CHECK(clipDepthAtKind(list, DrawKind::BeginLayer) == 1);
        CHECK(clipDepthAtKind(list, DrawKind::EndLayer) == 0);
        CHECK(clipDepthAt(list, boxIndex(list, 0.0f, 1.0f, 0.0f)) == 1);
        CHECK(clipDepthAt(list, boxIndex(list, 1.0f, 0.0f, 0.0f)) == 0);
    }

    TEST_CASE("fixed compositing: a faded group without fixed content keeps its composite inside the clip") {
        LayoutTree f;
        auto *clipper = f.add(f.root, R"({"width":100,"height":100,"overflow":"hidden"})");
        auto *faded = f.add(clipper, R"({"width":300,"height":300,"opacity":0.5})");
        fill(f.add(faded, R"({"width":300,"height":50})"), 0.0f, 1.0f, 0.0f);
        fill(f.add(faded, R"({"width":300,"height":50})"), 1.0f, 0.0f, 0.0f);
        f.settle();

        const DrawList list = drawnFrame(f.root);

        const DrawCmd *layer = firstOfKind(list, DrawKind::BeginLayer);
        REQUIRE(layer);
        CHECK(layer->clip.x + layer->clip.w <= 100.0f);
        CHECK(clipDepthAtKind(list, DrawKind::EndLayer) == 1);
    }
}
