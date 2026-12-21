#include <doctest/doctest.h>

#include "text_draw_fixtures.h"

#include "render/backend/draw/draw_list.h"
#include "render/primitive_node.h"

namespace creact::test {
    TEST_CASE("box shadow draw: the shadow instance draws ahead of the body") {
        PrimitiveNode n;
        n.type = PrimitiveType::Box;
        n.layout = {10, 10, 100, 50};
        n.paint.background = {1, 1, 1, 1};
        n.paint.opacity = 1.0f;
        n.paint.editDecor().boxShadow[0].present = true;
        n.paint.editDecor().boxShadow[0].offsetX = 0;
        n.paint.editDecor().boxShadow[0].offsetY = 4.0f;
        n.paint.editDecor().boxShadow[0].blur = 24.0f;
        n.paint.editDecor().boxShadow[0].spread = 0.0f;
        n.paint.editDecor().boxShadow[0].r = 0.0f;
        n.paint.editDecor().boxShadow[0].g = 0.0f;
        n.paint.editDecor().boxShadow[0].b = 0.0f;
        n.paint.editDecor().boxShadow[0].a = 0.3f;

        DrawList list;
        list.build(&n, nullResolver, nullptr);

        REQUIRE(list.boxes().size() == 2);
        const BoxInstance &shadow = list.boxes()[0];
        const BoxInstance &body = list.boxes()[1];

        CHECK(shadow.fillA == doctest::Approx(0.3f));
        CHECK(body.fillA == doctest::Approx(1.0f));

        CHECK(shadow.bordA == doctest::Approx(0.0f));
        CHECK(shadow.borderWidth == doctest::Approx(0.0f));

        CHECK(shadow.y == doctest::Approx(body.y + 4.0f));
    }

    TEST_CASE("box shadow draw: two stacked shadows draw last to first, then the body") {
        PrimitiveNode n;
        n.type = PrimitiveType::Box;
        n.layout = {0, 0, 64, 64};
        n.paint.background = {0.5f, 0.5f, 0.5f, 1.0f};
        n.paint.opacity = 1.0f;
        n.paint.editDecor().boxShadow[0].present = true;
        n.paint.editDecor().boxShadow[0].offsetY = 2.0f;
        n.paint.editDecor().boxShadow[0].a = 1.0f;
        n.paint.editDecor().boxShadow[1].present = true;
        n.paint.editDecor().boxShadow[1].offsetY = 8.0f;
        n.paint.editDecor().boxShadow[1].a = 1.0f;

        DrawList list;
        list.build(&n, nullResolver, nullptr);

        REQUIRE(list.boxes().size() == 3);
        CHECK(list.boxes()[0].y == doctest::Approx(8.0f));
        CHECK(list.boxes()[1].y == doctest::Approx(2.0f));
        CHECK(list.boxes()[2].y == doctest::Approx(0.0f));
        CHECK(list.boxes()[2].fillA == doctest::Approx(1.0f));
    }
}
