#include "image_loads_fixture.h"

#include "render/image_decode.h"

#include <doctest/doctest.h>

namespace creact::test {
    TEST_CASE("image natural size: file headers give the natural size without decoding") {
        ImageLoadsFixture f;
        const auto size = [&](const char *asset) { return creact::probeImageSize(f.assets, asset); };

        CHECK(size("wide.bmp").width == 200u);
        CHECK(size("wide.bmp").height == 50u);
        CHECK(size("photo.png").width == 640u);
        CHECK(size("photo.png").height == 480u);
        CHECK(size("clip.gif").width == 12u);
        CHECK(size("clip.gif").height == 8u);
        CHECK_FALSE(size("missing.png"));
        CHECK_FALSE(size("junk.png"));
        CHECK_FALSE(size("broken.gif"));
        CHECK_FALSE(size("icon.svg"));

        const creact::DecodedImage decoded = creact::decodeImage(f.assets, "wide.bmp");
        REQUIRE(decoded);
        CHECK(decoded.width == 200u);
        CHECK(decoded.height == 50u);
    }

    TEST_CASE("image natural size: an image without width or height takes its natural size") {
        ImageLoadsFixture f;
        PrimitiveNode *img = f.image(R"({"asset":"wide.bmp"})");
        f.frame();

        CHECK(img->layout.w == doctest::Approx(200.0f));
        CHECK(img->layout.h == doctest::Approx(50.0f));
    }

    TEST_CASE("image natural size: one fixed side keeps the aspect ratio") {
        ImageLoadsFixture f;
        PrimitiveNode *byWidth = f.image(R"({"asset":"wide.bmp","width":100})");
        PrimitiveNode *byHeight = f.image(R"({"asset":"wide.bmp","height":10})");
        PrimitiveNode *both = f.image(R"({"asset":"wide.bmp","width":20,"height":20})");
        PrimitiveNode *capped = f.image(R"({"asset":"photo.png","maxWidth":320})");
        f.frame();

        CHECK(byWidth->layout.w == doctest::Approx(100.0f));
        CHECK(byWidth->layout.h == doctest::Approx(25.0f));
        CHECK(byHeight->layout.w == doctest::Approx(40.0f));
        CHECK(byHeight->layout.h == doctest::Approx(10.0f));
        CHECK(both->layout.w == doctest::Approx(20.0f));
        CHECK(both->layout.h == doctest::Approx(20.0f));
        CHECK(capped->layout.w == doctest::Approx(320.0f));
        CHECK(capped->layout.h == doctest::Approx(240.0f));
    }

    TEST_CASE("image natural size: a height cap scales the width with it, and the tighter of two caps wins") {
        ImageLoadsFixture f;
        PrimitiveNode *byMaxHeight = f.image(R"({"asset":"photo.png","maxHeight":120})");
        PrimitiveNode *bothCaps = f.image(R"({"asset":"photo.png","maxWidth":320,"maxHeight":120})");
        f.frame();

        CHECK(byMaxHeight->layout.w == doctest::Approx(160.0f));
        CHECK(byMaxHeight->layout.h == doctest::Approx(120.0f));
        CHECK(bothCaps->layout.w == doctest::Approx(160.0f));
        CHECK(bothCaps->layout.h == doctest::Approx(120.0f));
    }

    TEST_CASE("image natural size: a stretching flex parent sets the cross side, the other follows the ratio") {
        ImageLoadsFixture f;
        PrimitiveNode *column = f.tree.add(
            f.tree.root, R"({"width":300,"display":"flex","flexDirection":"column","alignItems":"stretch"})");
        PrimitiveNode *img = f.tree.add(column, R"({"asset":"wide.bmp"})", PrimitiveType::Image);
        f.loads.track(img);
        f.frame();

        CHECK(img->layout.w == doctest::Approx(300.0f));
        CHECK(img->layout.h == doctest::Approx(75.0f));
    }

    TEST_CASE("image natural size: an image measures 0x0 until it is read, then re-measures") {
        ImageLoadsFixture f;
        PrimitiveNode *img = f.image(R"({"asset":"square.bmp"})");
        f.tree.settle();
        CHECK(img->layout.w == doctest::Approx(0.0f));
        CHECK(img->layout.h == doctest::Approx(0.0f));

        f.loads.update(&f.assets, f.tree.layout);
        CHECK(f.tree.layout.isDirty());
        f.tree.settle();
        CHECK(img->layout.w == doctest::Approx(30.0f));
        CHECK(img->layout.h == doctest::Approx(30.0f));

        f.tree.props(img, R"({"asset":"wide.bmp"})");
        f.frame();
        CHECK(img->layout.w == doctest::Approx(200.0f));
        CHECK(img->layout.h == doctest::Approx(50.0f));
    }
}
