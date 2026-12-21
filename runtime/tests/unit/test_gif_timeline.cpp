#include "render/gif/gif_scan.h"
#include "render/gif/gif_timeline.h"

#include <doctest/doctest.h>

namespace creact::test {
    TEST_CASE("gif timeline: a looping timeline follows the frame delays forever") {
        const GifTimeline forever({100, 50, 200}, kGifPlaysForever);
        CHECK(forever.loopMs() == doctest::Approx(350.0));
        CHECK(forever.at(0.0).frame == 0);
        CHECK(forever.at(0.0).untilMs == doctest::Approx(100.0));
        CHECK(forever.at(99.9).frame == 0);
        CHECK(forever.at(100.0).frame == 1);
        CHECK(forever.at(100.0).untilMs == doctest::Approx(150.0));
        CHECK(forever.at(349.0).frame == 2);
        CHECK(forever.at(350.0).frame == 0);
        CHECK(forever.at(350.0).loop == 1u);
        CHECK(forever.at(350.0).untilMs == doctest::Approx(450.0));
        CHECK(forever.at(-5.0).frame == 0);
        CHECK_FALSE(forever.at(1e9).final());
        CHECK(forever.startOf(1, 2) == doctest::Approx(800.0));
    }

    TEST_CASE("gif timeline: a finite timeline stops on the last frame after the last play") {
        const GifTimeline twice({100, 50, 200}, 2);
        CHECK(twice.at(349.0).frame == 2);
        CHECK_FALSE(twice.at(349.0).final());
        CHECK(twice.at(450.0).frame == 1);
        CHECK(twice.at(500.0).frame == 2);
        CHECK(twice.at(500.0).final());
        CHECK(twice.at(5000.0).frame == 2);
        CHECK(twice.at(5000.0).final());
    }
}
