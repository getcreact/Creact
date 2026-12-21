#include <doctest/doctest.h>

#include "compositing_fixtures.h"

#include <algorithm>
#include <string>

namespace creact::test {
    TEST_CASE("compositing: a faded parent with overlapping children composites one layer") {
        NodeTree t;
        PrimitiveNode *root = t.make(PrimitiveType::Box, 0, 0, 400, 300);
        PrimitiveNode *group = t.box(20, 20, 100, 100, root);
        group->paint.opacity = 0.5f;
        t.box(30, 30, 50, 50, group, Color{0, 1, 0, 1});
        t.box(50, 50, 50, 50, group, Color{0, 0, 1, 1});

        DrawList list;
        list.setViewport(400, 300);
        list.build(root, nullResolver, nullptr, 1.0f);

        CHECK(list.layerCount() == 1);
        REQUIRE(countKind(list, DrawKind::BeginLayer) == 1);
        REQUIRE(countKind(list, DrawKind::EndLayer) == 1);
        for (const BoxInstance &b: list.boxes()) CHECK(b.fillA == doctest::Approx(1.0f));

        const DrawCmd *begin = firstOfKind(list, DrawKind::BeginLayer);
        CHECK(begin->clip.x == doctest::Approx(19.0f));
        CHECK(begin->clip.w == doctest::Approx(102.0f));
        const DrawCmd *end = firstOfKind(list, DrawKind::EndLayer);
        REQUIRE(end->instanceFirst < list.images().size());
        const ImageInstance &composite = list.images()[end->instanceFirst];
        CHECK(composite.premultiplied == doctest::Approx(1.0f));
        CHECK(composite.a == doctest::Approx(0.5f));
        CHECK(composite.r == doctest::Approx(0.5f));
        CHECK(composite.x == doctest::Approx(19.0f));
        CHECK(composite.uvX == doctest::Approx(1.0f / 128.0f));
        CHECK(composite.uvW == doctest::Approx(102.0f / 128.0f));
        REQUIRE(begin->layer >= 0);
        CHECK(list.layerRects()[size_t(begin->layer)].targetW == 128);
    }

    TEST_CASE("compositing: a faded group's layer grows to hold a blurred text shadow") {
        NodeTree t;
        PrimitiveNode *root = t.make(PrimitiveType::Box, 0, 0, 400, 300);
        PrimitiveNode *group = t.box(100, 100, 100, 100, root);
        group->paint.opacity = 0.8f;
        PrimitiveNode *label = t.make(PrimitiveType::Text, 110, 110, 80, 20, group);
        label->paint.textValue = "Hi";
        label->paint.fontSize = 16;
        ShadowSpec &shadow = label->paint.editTextShadow()[0];
        shadow.present = true;
        shadow.blur = 20.0f;
        shadow.a = 1.0f;

        InkedGlyphs glyphs;
        DrawList list;
        list.setViewport(400, 300);
        list.build(root, nullResolver, &glyphs, 1.0f);

        const DrawCmd *shadowCmd = firstOfKind(list, DrawKind::TextShadow);
        REQUIRE(shadowCmd);
        const TextInstance &glyph = list.texts()[shadowCmd->instanceFirst];
        const DrawCmd *begin = firstOfKind(list, DrawKind::BeginLayer);
        REQUIRE(begin);
        CHECK(begin->clip.x <= glyph.x - 30.0f);
        CHECK(begin->clip.y <= glyph.y - 30.0f);
    }

    TEST_CASE("compositing: a faded group's layer grows to hold a blurred image drop shadow") {
        NodeTree t;
        PrimitiveNode *root = t.make(PrimitiveType::Box, 0, 0, 400, 300);
        PrimitiveNode *group = t.box(100, 100, 100, 100, root);
        group->paint.opacity = 0.8f;
        PrimitiveNode *image = t.make(PrimitiveType::Image, 110, 110, 50, 50, group);
        image->editMedia().imageAsset = "a.png";
        ShadowSpec &shadow = image->paint.editDecor().filterDropShadow;
        shadow.present = true;
        shadow.blur = 20.0f;
        shadow.a = 1.0f;

        int texture = 0;
        DrawList list;
        list.setViewport(400, 300);
        list.build(root, [&texture](std::string_view) -> void * { return &texture; }, nullptr, 1.0f);

        REQUIRE(countKind(list, DrawKind::ImageShadow) == 1);
        const DrawCmd *begin = firstOfKind(list, DrawKind::BeginLayer);
        REQUIRE(begin);
        CHECK(begin->clip.x <= 110.0f - 30.0f);
        CHECK(begin->clip.y <= 110.0f - 30.0f);
    }

    TEST_CASE("compositing: an opacity group that paints one thing is flattened, not layered") {
        NodeTree t;
        PrimitiveNode *root = t.make(PrimitiveType::Box, 0, 0, 400, 300);
        PrimitiveNode *scrim = t.box(0, 0, 400, 300, root, Color{0, 0, 0, 0.6f});
        scrim->paint.opacity = 0.5f;
        PrimitiveNode *wrapper = t.make(PrimitiveType::Box, 0, 0, 100, 100, root);
        wrapper->paint.opacity = 0.25f;
        t.box(0, 0, 10, 10, wrapper);

        DrawList list;
        list.setViewport(400, 300);
        list.build(root, nullResolver, nullptr, 1.0f);

        CHECK(list.layerCount() == 0);
        CHECK(countKind(list, DrawKind::BeginLayer) == 0);
        REQUIRE(list.boxes().size() == 2);
        CHECK(list.boxes()[0].fillA == doctest::Approx(0.3f));
        CHECK(list.boxes()[1].fillA == doctest::Approx(0.25f));
    }

    TEST_CASE("compositing: plain text in a faded group is flattened") {
        NodeTree t;
        PrimitiveNode *label = t.make(PrimitiveType::Text, 0, 0, 100, 20);
        label->paint.textValue = "Hello";
        label->paint.opacity = 0.5f;
        InkedGlyphs glyphs;
        DrawList list;
        list.setViewport(400, 300);
        list.build(label, nullResolver, &glyphs, 1.0f);

        CHECK(list.layerCount() == 0);
        REQUIRE_FALSE(list.texts().empty());
        CHECK(list.texts()[0].a == doctest::Approx(0.5f));
    }

    TEST_CASE("compositing: nested opacity groups each get a layer and composite in order") {
        NodeTree t;
        PrimitiveNode *outer = t.box(0, 0, 200, 200);
        outer->paint.opacity = 0.5f;
        PrimitiveNode *inner = t.box(10, 10, 100, 100, outer, Color{0, 1, 0, 1});
        inner->paint.opacity = 0.5f;
        t.box(20, 20, 50, 50, inner, Color{0, 0, 1, 1});

        DrawList list;
        list.setViewport(400, 300);
        list.build(outer, nullResolver, nullptr, 1.0f);

        CHECK(list.layerCount() == 2);
        int depth = 0, maxDepth = 0;
        for (const DrawCmd &c: list.commands()) {
            if (c.kind == DrawKind::BeginLayer) maxDepth = std::max(maxDepth, ++depth);
            if (c.kind == DrawKind::EndLayer) --depth;
            CHECK(depth >= 0);
        }
        CHECK(depth == 0);
        CHECK(maxDepth == 2);
    }

    TEST_CASE("compositing: with layers off, opacity multiplies into each box") {
        NodeTree t;
        PrimitiveNode *group = t.box(0, 0, 100, 100);
        group->paint.opacity = 0.5f;
        t.box(10, 10, 50, 50, group);
        t.box(20, 20, 50, 50, group);

        DrawList list;
        list.setViewport(400, 300);
        list.setFeatures(DrawFeatures{.layers = false});
        list.build(group, nullResolver, nullptr, 1.0f);
        CHECK(countKind(list, DrawKind::BeginLayer) == 0);
        for (const BoxInstance &b: list.boxes()) CHECK(b.fillA == doctest::Approx(0.5f));
    }

    TEST_CASE("compositing: an opacity group that lands off screen emits nothing") {
        NodeTree t;
        PrimitiveNode *root = t.make(PrimitiveType::Box, 0, 0, 400, 300);
        root->overflow = OverflowMode::Hidden;
        PrimitiveNode *group = t.make(PrimitiveType::Box, 0, 0, 400, 300, root);
        group->paint.opacity = 0.5f;
        t.box(-200, 0, 150, 50, group);
        t.box(-180, 10, 150, 50, group);

        DrawList list;
        list.setViewport(400, 300);
        list.build(root, nullResolver, nullptr, 1.0f);
        CHECK(countKind(list, DrawKind::BeginLayer) == 0);
        CHECK(list.boxes().empty());
    }

    TEST_CASE("compositing: faded single boxes between opaque ones stay in one draw") {
        NodeTree t;
        PrimitiveNode *root = t.box(0, 0, 400, 300);
        for (int i = 0; i < 4; ++i) {
            PrimitiveNode *mover = t.box(10.0f + 50.0f * float(i), 10, 40, 40, root);
            mover->paint.opacity = i % 2 == 0 ? 0.5f : 1.0f;
        }

        DrawList list;
        list.setViewport(400, 300);
        list.build(root, nullResolver, nullptr, 1.0f);

        REQUIRE(list.boxes().size() == 5);
        CHECK(countKind(list, DrawKind::BeginLayer) == 0);
        REQUIRE(list.commands().size() == 1);
        CHECK(list.commands()[0].instanceCount == 5);
        CHECK(list.boxes()[1].fillA == doctest::Approx(0.5f));
    }
}
