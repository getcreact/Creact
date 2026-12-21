#include <doctest/doctest.h>

#include "compositing_fixtures.h"

#include <cmath>

namespace creact::test {
    TEST_CASE("compositing: a clip under translation stays a scissor rectangle") {
        NodeTree t;
        PrimitiveNode *clip = t.box(0, 0, 100, 50);
        clip->overflow = OverflowMode::Hidden;
        setCssTransform(clip, "translate(20px, 5px)");
        t.box(0, 0, 10, 10, clip);
        DrawList list;
        list.build(clip, nullResolver, nullptr, 1.0f);

        const DrawCmd *begin = firstOfKind(list, DrawKind::BeginClip);
        REQUIRE(begin);
        CHECK(begin->shape == -1);
        CHECK(begin->clip.x == doctest::Approx(20.0f));
        CHECK(begin->clip.y == doctest::Approx(5.0f));
        CHECK(begin->clip.w == doctest::Approx(100.0f));
        CHECK(list.clipShapes().empty());
    }

    TEST_CASE("compositing: a clip under rotation becomes a shape bounded by its rotated extent") {
        NodeTree t;
        PrimitiveNode *clip = t.box(0, 0, 100, 100);
        clip->overflow = OverflowMode::Hidden;
        setCssTransform(clip, "rotate(45deg)");
        t.box(0, 0, 100, 100, clip);
        DrawList list;
        list.build(clip, nullResolver, nullptr, 1.0f);

        const DrawCmd *begin = firstOfKind(list, DrawKind::BeginClip);
        REQUIRE(begin);
        REQUIRE(begin->shape == 0);
        const float diagonal = 100.0f * std::sqrt(2.0f);
        CHECK(begin->clip.w == doctest::Approx(diagonal).epsilon(0.001));
        const ClipShape &s = list.clipShapes()[0];
        CHECK(s.halfW == doctest::Approx(50.0f));
        const Affine2D toLocal{s.toLocal[0], s.toLocal[1], s.toLocal[2], s.toLocal[3], s.toLocal[4], s.toLocal[5]};
        const Point2D centre = toLocal.apply(50.0f, 50.0f);
        CHECK(approxPx(centre.x) == doctest::Approx(0.0f));
        CHECK(approxPx(centre.y) == doctest::Approx(0.0f));
    }

    TEST_CASE("compositing: overflow hidden with border-radius clips to the rounded padding box") {
        NodeTree t;
        PrimitiveNode *card = t.box(10, 10, 100, 60);
        card->overflow = OverflowMode::Hidden;
        card->paint.borderRadiusTL = card->paint.borderRadiusTR = card->paint.borderRadiusBR =
            card->paint.borderRadiusBL = 12.0f;
        card->paint.borderWidth = 2.0f;
        card->paint.borderColor = {0, 0, 0, 1};
        t.box(10, 10, 100, 60, card, Color{0, 0, 1, 1});
        DrawList list;
        list.build(card, nullResolver, nullptr, 1.0f);

        const DrawCmd *begin = firstOfKind(list, DrawKind::BeginClip);
        REQUIRE(begin);
        CHECK(begin->clip.x == doctest::Approx(12.0f));
        CHECK(begin->clip.w == doctest::Approx(96.0f));
        REQUIRE(begin->shape == 0);
        const ClipShape &s = list.clipShapes()[0];
        CHECK(s.halfW == doctest::Approx(48.0f));
        CHECK(s.halfH == doctest::Approx(28.0f));
        for (float r: s.radii) CHECK(r == doctest::Approx(10.0f));
    }
}
