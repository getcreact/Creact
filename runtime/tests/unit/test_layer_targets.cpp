#include "compositing_fixtures.h"
#include "paint_key_fixture.h"
#include "render/backend/draw/draw_list.h"
#include "render/backend/draw/draw_types.h"
#include "render/backend/draw/layer_rect.h"

#include <doctest/doctest.h>

#include <cstddef>
#include <string>

namespace creact::test {
    namespace {
        void *noTexture(std::string_view) {
            return nullptr;
        }

        void buildInto(DrawList &list, PrimitiveNode *root, float scale, DrawFeatures features = DrawFeatures{}) {
            list.setFeatures(features);
            list.setViewport(200.0f, 100.0f);
            list.build(root, noTexture, nullptr, scale, scale);
        }

        void addFadedPair(PaintKeyFixture &f) {
            PrimitiveNode *group = f.add(f.root, R"J({"position":"absolute","left":20,"top":20,"width":60,)J"
                                                 R"J("height":40,"opacity":0.5})J");
            f.add(group, R"J({"position":"absolute","left":0,"top":0,"width":40,"height":40,)J"
                         R"J("backgroundColor":"#ff0000"})J");
            f.add(group, R"J({"position":"absolute","left":20,"top":10,"width":40,"height":30,)J"
                         R"J("backgroundColor":"#00ff00"})J");
        }

        void addFrostedGlass(PaintKeyFixture &f) {
            f.add(f.root, R"J({"position":"absolute","left":50,"top":20,"width":80,"height":40,)J"
                          R"J("backgroundColor":"rgba(255,255,255,0.2)","backdropFilter":"blur(4px)"})J");
        }

        void paintRoot(PaintKeyFixture &f) {
            f.props(f.root, R"J({"backgroundColor":"#ff0000"})J");
        }
    }

    TEST_CASE("layer targets: a faded group gets a layer target sized to its bounds, not the viewport") {
        PaintKeyFixture f;
        addFadedPair(f);
        f.settle(200.0f, 100.0f);
        DrawList list;
        buildInto(list, f.root, 1.5f);

        const DrawCmd *begin = firstOfKind(list, DrawKind::BeginLayer);
        const DrawCmd *end = firstOfKind(list, DrawKind::EndLayer);
        REQUIRE(begin);
        REQUIRE(end);
        CHECK(begin->layer == end->layer);
        const LayerRect *rect = entryAt(list.layerRects(), begin->layer);
        REQUIRE(rect);
        CHECK(rect->x == 28);
        CHECK(rect->y == 28);
        CHECK(rect->w == 94);
        CHECK(rect->h == 64);
        CHECK(rect->targetW == 128);
        CHECK(rect->targetH == 64);

        const ImageInstance &composite = list.images()[end->instanceFirst];
        CHECK(composite.x == 19.0f);
        CHECK(composite.w == 62.0f);
        CHECK(composite.uvX == doctest::Approx(0.5f / 128.0f));
        CHECK(composite.uvW == doctest::Approx(93.0f / 128.0f));
        CHECK(composite.uvY == doctest::Approx(0.5f / 64.0f));
        CHECK(composite.uvH == doctest::Approx(63.0f / 64.0f));
    }

    TEST_CASE("layer targets: a bottom-up layer target flips the composite rows inside its own target") {
        PaintKeyFixture f;
        addFadedPair(f);
        f.settle(200.0f, 100.0f);
        DrawList list;
        DrawFeatures features;
        features.layerFlipV = true;
        buildInto(list, f.root, 1.0f, features);

        const DrawCmd *end = firstOfKind(list, DrawKind::EndLayer);
        REQUIRE(end);
        const LayerRect &rect = list.layerRects()[size_t(end->layer)];
        const ImageInstance &composite = list.images()[end->instanceFirst];
        CHECK(rect.y == 18);
        CHECK(rect.h == 43);
        CHECK(composite.uvY == doctest::Approx(1.0f - 1.0f / float(rect.targetH)));
        CHECK(composite.uvH == doctest::Approx(-42.0f / float(rect.targetH)));
    }

    TEST_CASE("layer targets: the root layer is only emitted when something reads the backdrop, and leads the list") {
        PaintKeyFixture plain;
        paintRoot(plain);
        addFadedPair(plain);
        plain.settle(200.0f, 100.0f);
        DrawList without;
        buildInto(without, plain.root, 1.0f);
        REQUIRE_FALSE(without.commands().empty());
        CHECK(without.commands().front().kind == DrawKind::Box);
        CHECK(countKind(without, DrawKind::BeginLayer) == 1);
        CHECK(without.layerCount() == 1);

        PaintKeyFixture frosted;
        paintRoot(frosted);
        addFrostedGlass(frosted);
        frosted.settle(200.0f, 100.0f);
        DrawList with;
        buildInto(with, frosted.root, 1.5f);
        REQUIRE_FALSE(with.commands().empty());
        const DrawCmd &first = with.commands().front();
        CHECK(first.kind == DrawKind::BeginLayer);
        CHECK(with.commands().back().kind == DrawKind::EndLayer);
        CHECK(with.commands().back().layer == first.layer);
        const LayerRect *root = entryAt(with.layerRects(), first.layer);
        REQUIRE(root);
        CHECK(root->x == 0);
        CHECK(root->w == 300);
        CHECK(root->targetW == 300);
        CHECK(root->targetH == 150);
        CHECK(countKind(with, DrawKind::Backdrop) == 1);
    }

    TEST_CASE("layer targets: building again without a reader drops the reserved root slot") {
        PaintKeyFixture frosted;
        paintRoot(frosted);
        addFrostedGlass(frosted);
        frosted.settle(200.0f, 100.0f);
        PaintKeyFixture plain;
        paintRoot(plain);
        plain.settle(200.0f, 100.0f);

        DrawList list;
        buildInto(list, frosted.root, 1.0f);
        REQUIRE_FALSE(list.commands().empty());
        CHECK(list.commands().front().kind == DrawKind::BeginLayer);

        buildInto(list, plain.root, 1.0f);
        REQUIRE_FALSE(list.commands().empty());
        CHECK(list.commands().front().kind == DrawKind::Box);
        CHECK(countKind(list, DrawKind::BeginLayer) == 0);
        list.clear();
        CHECK(list.commands().empty());
    }
}
