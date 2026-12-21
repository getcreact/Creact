#include "paint_draw_fixture.h"

#include "render/backend/draw/draw_list.h"
#include "render/backend/draw/draw_types.h"
#include "render/primitive_node.h"
#include "render/style/length_percentage.h"
#include "render/style/paint_effects.h"

#include <doctest/doctest.h>

namespace creact::test {
    namespace {
        FittedRect fitCentredInWideBox(ObjectFit fit, float imageW, float imageH) {
            return fitObject(fit, kCenterPosition, kCenterPosition, 200.0f, 100.0f, imageW, imageH);
        }
    }

    TEST_CASE("paint object fit: contain and cover scale the image to fit inside or cover the box") {
        const FittedRect contained = fitCentredInWideBox(ObjectFit::Contain, 100.0f, 100.0f);
        CHECK(contained.w == doctest::Approx(100.0f));
        CHECK(contained.x == doctest::Approx(50.0f));

        const FittedRect covered = fitCentredInWideBox(ObjectFit::Cover, 100.0f, 100.0f);
        CHECK(covered.w == doctest::Approx(200.0f));
        CHECK(covered.y == doctest::Approx(-50.0f));
    }

    TEST_CASE("paint object fit: none keeps the image size and follows object-position") {
        const FittedRect r = fitObject(ObjectFit::None, LengthPercentage{0.0f, 10.0f}, LengthPercentage{100.0f, 0.0f},
                                       200.0f, 100.0f, 40.0f, 20.0f);
        CHECK(r.x == doctest::Approx(10.0f));
        CHECK(r.y == doctest::Approx(80.0f));
    }

    TEST_CASE("paint object fit: scale-down keeps a small image and shrinks a large one") {
        const FittedRect small = fitCentredInWideBox(ObjectFit::ScaleDown, 40.0f, 20.0f);
        CHECK(small.w == doctest::Approx(40.0f));

        const FittedRect large = fitCentredInWideBox(ObjectFit::ScaleDown, 400.0f, 100.0f);
        CHECK(large.w == doctest::Approx(200.0f));
        CHECK(large.h == doctest::Approx(50.0f));
    }

    TEST_CASE("paint object fit: cover crops the texture range instead of drawing outside the box") {
        PaintDrawFixture f;
        PrimitiveNode *img = f.add(f.root,
                                   R"J({"width":200,"height":100,"imageAsset":"a.png","objectFit":"cover",)J"
                                   R"J("objectPosition":"left top"})J",
                                   PrimitiveType::Image);
        img->editMedia().image.width = 100.0f;
        img->editMedia().image.height = 100.0f;
        f.settle();
        const DrawList list = f.draw();
        REQUIRE(list.images().size() == 1);
        const ImageInstance &i = list.images()[0];
        CHECK(i.w == doctest::Approx(200.0f));
        CHECK(i.h == doctest::Approx(100.0f));
        CHECK(i.uvY == doctest::Approx(0.0f));
        CHECK(i.uvH == doctest::Approx(0.5f));
    }
}
