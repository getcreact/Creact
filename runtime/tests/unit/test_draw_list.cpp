#include <doctest/doctest.h>

#include "compositing_fixtures.h"

#include "render/backend/draw/draw_list.h"
#include "render/style/transform_parser.h"

#include <optional>
#include <string>

namespace creact::test {
    namespace {
        bool instancesInRange(const DrawList &list, const DrawCmd &c) {
            const size_t end = c.instanceFirst + c.instanceCount;
            switch (c.kind) {
                case DrawKind::Box: return end <= list.boxes().size();
                case DrawKind::Text:
                case DrawKind::TextShadow: return end <= list.texts().size();
                case DrawKind::Image:
                case DrawKind::ImageShadow:
                case DrawKind::EndLayer: return end <= list.images().size();
                case DrawKind::BeginClip:
                case DrawKind::EndClip:
                case DrawKind::BeginLayer:
                case DrawKind::Backdrop: return true;
            }

            return false;
        }

        DrawList drawn(PrimitiveNode *root) {
            DrawList list;
            list.build(root, nullResolver, nullptr, 1.0f);

            return list;
        }
    }

    TEST_CASE("draw list: a null root produces nothing") {
        const DrawList list = drawn(nullptr);

        CHECK(list.commands().empty());
        CHECK(list.boxes().empty());
        CHECK(list.texts().empty());
        CHECK(list.images().empty());
    }

    TEST_CASE("draw list: a fully transparent box emits no geometry") {
        NodeTree t;
        const DrawList list = drawn(t.make(PrimitiveType::Box, 0, 0, 100, 100));

        CHECK(list.boxes().empty());
        CHECK(list.commands().empty());
    }

    TEST_CASE("draw list: a zero-sized node is skipped but its children are not") {
        NodeTree t;
        PrimitiveNode *root = t.make(PrimitiveType::Box, 0, 0, 0, 0);
        t.box(5, 6, 20, 30, root);

        const DrawList list = drawn(root);

        REQUIRE(list.boxes().size() == 1);
        CHECK(list.boxes()[0].x == doctest::Approx(5.0f));
        CHECK(list.boxes()[0].y == doctest::Approx(6.0f));
    }

    TEST_CASE("draw list: an opaque box lands in one box command") {
        NodeTree t;
        PrimitiveNode *root = t.box(10, 20, 30, 40);
        root->paint.borderRadiusTL = 4;
        root->paint.borderRadiusTR = 5;
        root->paint.borderRadiusBR = 6;
        root->paint.borderRadiusBL = 7;

        const DrawList list = drawn(root);

        REQUIRE(list.commands().size() == 1);
        CHECK(list.commands()[0].kind == DrawKind::Box);
        CHECK(list.commands()[0].instanceFirst == 0);
        CHECK(list.commands()[0].instanceCount == 1);

        REQUIRE(list.boxes().size() == 1);
        const BoxInstance &b = list.boxes()[0];
        CHECK(b.x == doctest::Approx(10.0f));
        CHECK(b.y == doctest::Approx(20.0f));
        CHECK(b.w == doctest::Approx(30.0f));
        CHECK(b.h == doctest::Approx(40.0f));
        CHECK(b.fillR == doctest::Approx(1.0f));
        CHECK(b.fillA == doctest::Approx(1.0f));
        CHECK(b.radTL == doctest::Approx(4.0f));
        CHECK(b.radTR == doctest::Approx(5.0f));
        CHECK(b.radBR == doctest::Approx(6.0f));
        CHECK(b.radBL == doctest::Approx(7.0f));
    }

    TEST_CASE("draw list: sibling boxes batch into a single instanced command") {
        NodeTree t;
        PrimitiveNode *root = t.box(0, 0, 200, 200);
        for (int i = 0; i < 4; ++i) t.box(float(i) * 10.0f, 0, 8, 8, root);

        const DrawList list = drawn(root);

        REQUIRE(list.commands().size() == 1);
        CHECK(list.commands()[0].kind == DrawKind::Box);
        CHECK(list.commands()[0].instanceCount == 5);
        CHECK(list.boxes().size() == 5);
    }

    TEST_CASE("draw list: rebuilding clears the previous frame") {
        NodeTree t;
        PrimitiveNode *root = t.box(0, 0, 10, 10);

        DrawList list;
        list.build(root, nullResolver, nullptr, 1.0f);
        REQUIRE(list.boxes().size() == 1);
        list.build(root, nullResolver, nullptr, 1.0f);
        CHECK(list.boxes().size() == 1);
        CHECK(list.commands().size() == 1);

        list.build(nullptr, nullResolver, nullptr, 1.0f);
        CHECK(list.boxes().empty());
        CHECK(list.commands().empty());
    }

    TEST_CASE("draw list: every command indexes its own instance array in range") {
        NodeTree t;
        PrimitiveNode *root = t.box(0, 0, 300, 300);
        root->overflow = OverflowMode::Hidden;
        for (int i = 0; i < 3; ++i) t.box(float(i) * 12.0f, 0, 10, 10, root);
        PrimitiveNode *img = t.make(PrimitiveType::Image, 0, 40, 16, 16, root);
        img->editMedia().imageAsset = "a.png";

        int token = 0;
        DrawList list;
        list.build(root, [&token](std::string_view) -> void * { return &token; }, nullptr, 1.0f);

        REQUIRE(countKind(list, DrawKind::Image) == 1);
        for (const DrawCmd &c: list.commands()) CHECK(instancesInRange(list, c));
    }

    TEST_CASE("draw list: a percentage translation resolves against the box's own size") {
        NodeTree t;
        PrimitiveNode *root = t.box(0, 0, 200, 80);
        const std::optional<TransformMatrix2x3> parsedTransform = parseTransform("translate(50%, -25%)");
        REQUIRE(parsedTransform);
        root->paint.transform = *parsedTransform;

        const DrawList list = drawn(root);

        REQUIRE(list.boxes().size() == 1);
        CHECK(list.boxes()[0].tfmTx == doctest::Approx(100.0f));
        CHECK(list.boxes()[0].tfmTy == doctest::Approx(-20.0f));
    }
}
