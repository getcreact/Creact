#include "compositing_fixtures.h"
#include "paint_key_fixture.h"

#include "render/backend/draw/draw_list.h"

#include <doctest/doctest.h>

#include <string>

namespace creact::test {
    namespace {
        DrawList buildList(PrimitiveNode *root) {
            int texture = 0;
            DrawList list;
            list.setViewport(400.0f, 300.0f);
            list.build(root, [&texture](std::string_view) -> void * { return &texture; }, nullptr, 1.0f);

            return list;
        }

        void addImage(PaintKeyFixture &f, const std::string &style) {
            f.add(f.root, R"J({"width":100,"height":60,"imageAsset":"a.png",)J" + style + "}", PrimitiveType::Image);
        }
    }

    TEST_CASE("image box paint: an image draws its background and border under the picture") {
        PaintKeyFixture f;
        addImage(f, R"J("backgroundColor":"#ff0000","borderWidth":4,"borderColor":"#00ff00")J");
        f.settle();
        const DrawList list = buildList(f.root);

        REQUIRE(list.boxes().size() == 1);
        CHECK(list.boxes()[0].fillA == doctest::Approx(1.0f));
        CHECK(list.boxes()[0].borderWidth == doctest::Approx(4.0f));
        REQUIRE(list.images().size() == 1);
        CHECK(list.images()[0].x == doctest::Approx(4.0f));
        CHECK(list.images()[0].w == doctest::Approx(100.0f));
        CHECK(list.commands().front().kind == DrawKind::Box);
        CHECK(list.commands().back().kind == DrawKind::Image);
    }

    TEST_CASE("image box paint: border-radius clips the picture to the rounded padding box") {
        PaintKeyFixture f;
        addImage(f, R"J("borderRadius":12)J");
        f.settle();
        const DrawList list = buildList(f.root);

        REQUIRE(countKind(list, DrawKind::BeginClip) == 1);
        REQUIRE(list.clipShapes().size() == 1);
        CHECK(list.clipShapes()[0].radii[0] == doctest::Approx(12.0f));
        CHECK(countKind(list, DrawKind::Image) == 1);
    }

    TEST_CASE("image box paint: an image without border-radius is not clipped") {
        PaintKeyFixture f;
        addImage(f, R"J("backgroundColor":"#ff0000")J");
        f.settle();

        CHECK(countKind(buildList(f.root), DrawKind::BeginClip) == 0);
    }

    TEST_CASE("image box paint: box-shadow draws behind the image, drop-shadow follows the picture only") {
        PaintKeyFixture f;
        addImage(f, R"J("boxShadow":"0 4px 8px #000")J");
        PaintKeyFixture dropped;
        addImage(dropped, R"J("filter":"drop-shadow(0 4px 8px #000)")J");
        f.settle();
        dropped.settle();

        CHECK(buildList(f.root).boxes().size() == 1);
        const DrawList shadowed = buildList(dropped.root);
        CHECK(shadowed.boxes().empty());
        CHECK(shadowed.images().size() == 2);
    }
}
