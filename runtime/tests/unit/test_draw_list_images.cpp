#include <doctest/doctest.h>

#include "compositing_fixtures.h"

#include "render/backend/draw/draw_list.h"

#include <string>
#include <vector>

namespace creact::test {
    TEST_CASE("draw list images: an image resolves its asset and carries the texture handle") {
        NodeTree t;
        PrimitiveNode *root = t.make(PrimitiveType::Image, 3, 4, 16, 16);
        root->editMedia().imageAsset = "sprites/icon.png";

        std::vector<std::string> asked;
        int token = 0;
        const auto resolver = [&](std::string_view asset) -> void * {
            asked.emplace_back(asset);

            return &token;
        };

        DrawList list;
        list.build(root, resolver, nullptr, 1.0f);

        REQUIRE_FALSE(asked.empty());
        CHECK(asked[0] == "sprites/icon.png");
        REQUIRE(list.images().size() == 1);
        CHECK(list.images()[0].x == doctest::Approx(3.0f));
        CHECK(list.images()[0].y == doctest::Approx(4.0f));
        CHECK(countKind(list, DrawKind::Image) == 1);
        const DrawCmd *image = firstOfKind(list, DrawKind::Image);
        REQUIRE(image);
        CHECK(image->texture == &token);
    }

    TEST_CASE("draw list images: an image whose asset does not resolve emits nothing") {
        NodeTree t;
        PrimitiveNode *root = t.make(PrimitiveType::Image, 0, 0, 16, 16);
        root->editMedia().imageAsset = "missing.png";

        DrawList list;
        list.build(root, nullResolver, nullptr, 1.0f);

        CHECK(list.images().empty());
        CHECK(countKind(list, DrawKind::Image) == 0);
    }

    TEST_CASE("draw list images: a nine-slice and a sprite draw their children") {
        for (const PrimitiveType type: {PrimitiveType::NineSlice, PrimitiveType::Sprite}) {
            NodeTree t;
            PrimitiveNode *panel = t.make(type, 0, 0, 100, 100);
            panel->editMedia().imageAsset = "panel.png";
            t.box(10, 10, 20, 20, panel);

            int token = 0;
            DrawList list;
            list.build(panel, [&token](std::string_view) -> void * { return &token; }, nullptr, 1.0f);

            CHECK(list.boxes().size() == 1);
        }
    }
}
