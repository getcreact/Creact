#include "image_loads_fixture.h"

#include <doctest/doctest.h>

#include <cstdint>
#include <string>
#include <vector>

namespace creact::test {
    TEST_CASE("image events: load fires once with the natural size") {
        ImageLoadsFixture f;
        PrimitiveNode *img = f.image(R"({"asset":"wide.bmp"})");
        f.frame();

        const std::vector<SentImageEvent> sent = f.drain();
        REQUIRE(sent.size() == 1);
        CHECK(sent[0].handle == img->handle);
        CHECK(sent[0].json == R"({"type":"load","naturalWidth":200,"naturalHeight":50})");

        f.tree.props(img, R"({"width":10})");
        f.frame();
        CHECK(f.drain().empty());
    }

    TEST_CASE("image events: missing, undecodable and unsupported assets fire error and measure 0x0") {
        ImageLoadsFixture f;
        PrimitiveNode *missing = f.image(R"({"asset":"nope.png"})");
        PrimitiveNode *junk = f.image(R"({"asset":"junk.png"})");
        PrimitiveNode *broken = f.image(R"({"asset":"broken.gif"})");
        PrimitiveNode *unsupported = f.image(R"({"asset":"icon.svg"})");
        f.frame();

        const std::vector<SentImageEvent> sent = f.drain();
        REQUIRE(sent.size() == 4);
        for (const SentImageEvent &s: sent) CHECK(s.json == kImageErrorEvent);
        CHECK(sent[0].handle == missing->handle);
        CHECK(sent[1].handle == junk->handle);
        CHECK(sent[2].handle == broken->handle);
        CHECK(sent[3].handle == unsupported->handle);
        CHECK(missing->layout.w == doctest::Approx(0.0f));
        CHECK(junk->layout.h == doctest::Approx(0.0f));
        CHECK(unsupported->layout.w == doctest::Approx(0.0f));
        CHECK(unsupported->layout.h == doctest::Approx(0.0f));
    }

    TEST_CASE("image events: gifs load with their logical screen size") {
        ImageLoadsFixture f;
        PrimitiveNode *img = f.image(R"({"asset":"clip.gif"})");
        f.frame();

        const std::vector<SentImageEvent> sent = f.drain();
        REQUIRE(sent.size() == 1);
        CHECK(sent[0].json == R"({"type":"load","naturalWidth":12,"naturalHeight":8})");
        CHECK(img->layout.w == doctest::Approx(12.0f));
    }

    TEST_CASE("image events: an asset change fires again, also for an already-read asset") {
        ImageLoadsFixture f;
        PrimitiveNode *img = f.image(R"({"asset":"wide.bmp"})");
        f.frame();
        CHECK(f.drain().size() == 1);

        f.tree.props(img, R"({"asset":"nope.png"})");
        f.frame();
        std::vector<SentImageEvent> sent = f.drain();
        REQUIRE(sent.size() == 1);
        CHECK(sent[0].json == kImageErrorEvent);

        f.tree.props(img, R"({"asset":"wide.bmp"})");
        PrimitiveNode *twin = f.image(R"({"asset":"wide.bmp"})");
        f.frame();
        sent = f.drain();
        REQUIRE(sent.size() == 2);
        CHECK(sent[0].handle == img->handle);
        CHECK(sent[1].handle == twin->handle);
        CHECK(sent[1].json == R"({"type":"load","naturalWidth":200,"naturalHeight":50})");
    }

    TEST_CASE("image events: a second asset change before dispatch replaces the pending event") {
        ImageLoadsFixture f;
        PrimitiveNode *img = f.image(R"({"asset":"wide.bmp"})");
        f.frame();
        f.tree.props(img, R"({"asset":"nope.png"})");
        f.frame();

        const std::vector<SentImageEvent> sent = f.drain();
        REQUIRE(sent.size() == 1);
        CHECK(sent[0].handle == img->handle);
        CHECK(sent[0].json == kImageErrorEvent);
    }

    TEST_CASE("image events: clearing the asset fires nothing and drops the size") {
        ImageLoadsFixture f;
        PrimitiveNode *img = f.image(R"({"asset":"square.bmp"})");
        f.frame();
        CHECK(f.drain().size() == 1);

        f.tree.props(img, R"({"asset":null})");
        f.frame();
        CHECK(f.drain().empty());
        CHECK(img->layout.w == doctest::Approx(0.0f));
    }

    TEST_CASE("image events: a destroyed node gets no event") {
        ImageLoadsFixture f;
        PrimitiveNode *first = f.image(R"({"asset":"square.bmp"})");
        PrimitiveNode *second = f.image(R"({"asset":"wide.bmp"})");
        PrimitiveNode *third = f.image(R"({"asset":"photo.png"})");
        f.frame();

        f.loads.forget(first);
        std::vector<uint32_t> handles;
        f.loads.dispatch([&](uint32_t handle, const std::string &) {
            handles.push_back(handle);
            if (handle == second->handle) f.loads.forget(third);
        });

        REQUIRE(handles.size() == 1);
        CHECK(handles[0] == second->handle);
        CHECK(f.loads.trackedCount() == 1);
    }
}
