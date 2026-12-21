#include "layout_fixture.h"

#include <doctest/doctest.h>

namespace creact::test {
    TEST_CASE("layout viewport: viewport units resolve against the live viewport and follow a resize") {
        LayoutTree f;
        auto *a = f.add(f.root, R"J({"width":"50vw","height":"calc(100vh - 20px)"})J");
        auto *b = f.add(f.root, R"J({"width":"min(100%, 150px)","height":"clamp(10px, 10vw, 60px)"})J");
        f.settle(400, 300);

        CHECK(a->layout.w == doctest::Approx(200));
        CHECK(a->layout.h == doctest::Approx(280));
        CHECK(b->layout.w == doctest::Approx(150));
        CHECK(b->layout.h == doctest::Approx(40));

        f.settle(800, 600);
        CHECK(a->layout.w == doctest::Approx(400));
        CHECK(a->layout.h == doctest::Approx(580));
        CHECK(b->layout.h == doctest::Approx(60));

        f.settle(100, 50);
        CHECK(b->layout.w == doctest::Approx(100));
        CHECK(b->layout.h == doctest::Approx(10));
    }

    TEST_CASE("layout viewport: viewport lengths reach margins, padding, insets and gap") {
        LayoutTree f;
        auto *row = f.add(f.root, R"J({"display":"flex","columnGap":"5vw","paddingLeft":"calc(1vw + 2px)"})J");
        auto *a = f.add(row, R"J({"width":10,"height":10,"marginLeft":"max(1vw, 3px)"})J");
        auto *b = f.add(row, R"({"width":10,"height":10})");
        auto *frame = f.add(f.root, R"({"position":"relative","height":100})");
        auto *pinned = f.add(frame, R"J({"position":"absolute","top":"2vh","left":"calc(1vw + 1px)",)J"
                                    R"("width":10,"height":10})");
        f.settle(400, 300);

        CHECK(a->layout.x == doctest::Approx(6 + 4));
        CHECK(b->layout.x == doctest::Approx(6 + 4 + 10 + 20));
        CHECK(pinned->layout.x == doctest::Approx(5));
        CHECK(pinned->layout.y == doctest::Approx(frame->layout.y + 6));

        f.settle(800, 600);

        CHECK(a->layout.x == doctest::Approx(10 + 8));
        CHECK(b->layout.x == doctest::Approx(10 + 8 + 10 + 40));
        CHECK(pinned->layout.x == doctest::Approx(9));
        CHECK(pinned->layout.y == doctest::Approx(frame->layout.y + 12));
    }
}
