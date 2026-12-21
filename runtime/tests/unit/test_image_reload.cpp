#include "image_builders.h"
#include "image_loads_fixture.h"
#include "layout_fixture.h"
#include "memory_host.h"

#include "layout/image_loads.h"

#include <doctest/doctest.h>

#include <cstdint>
#include <map>
#include <string>

namespace creact::test {
    TEST_CASE("image reload: reloading one file re-reads its size without firing again") {
        std::map<std::string, std::string> files{{"a.bmp", bmp(10, 10)}};
        const MemoryAssets before(files);
        files["a.bmp"] = bmp(40, 20);
        const MemoryAssets after(files);

        LayoutTree tree{1};
        ImageLoads loads;
        PrimitiveNode *img = tree.add(tree.root, R"({"asset":"a.bmp","alignSelf":"flex-start"})", PrimitiveType::Image);
        loads.track(img);
        loads.update(&before, tree.layout);
        tree.settle();
        CHECK(img->layout.w == doctest::Approx(10.0f));
        loads.dispatch([](uint32_t, const std::string &) {});

        loads.update(&after, tree.layout);
        CHECK(img->media().image.width == doctest::Approx(10.0f));

        loads.reload("a.bmp");
        loads.update(&after, tree.layout);
        tree.settle();
        CHECK(img->layout.w == doctest::Approx(40.0f));
        CHECK(img->layout.h == doctest::Approx(20.0f));
        CHECK_FALSE(loads.hasPending());
    }

    TEST_CASE("image reload: reloading everything re-reads every image without firing again") {
        ImageLoadsFixture f;
        PrimitiveNode *wide = f.image(R"({"asset":"wide.bmp"})");
        PrimitiveNode *square = f.image(R"({"asset":"square.bmp"})");
        f.frame();
        CHECK(f.drain().size() == 2);

        const MemoryAssets swapped({{"wide.bmp", bmp(40, 20)}, {"square.bmp", bmp(8, 16)}});
        f.loads.reload("");
        f.frame(swapped);

        CHECK(wide->layout.w == doctest::Approx(40.0f));
        CHECK(wide->layout.h == doctest::Approx(20.0f));
        CHECK(square->layout.w == doctest::Approx(8.0f));
        CHECK(square->layout.h == doctest::Approx(16.0f));
        CHECK_FALSE(f.loads.hasPending());
    }

    TEST_CASE("image reload: reloading one asset leaves the other images alone") {
        ImageLoadsFixture f;
        PrimitiveNode *wide = f.image(R"({"asset":"wide.bmp"})");
        PrimitiveNode *square = f.image(R"({"asset":"square.bmp"})");
        f.frame();

        const MemoryAssets swapped({{"wide.bmp", bmp(40, 20)}, {"square.bmp", bmp(8, 16)}});
        f.loads.reload("wide.bmp");
        f.frame(swapped);

        CHECK(wide->layout.w == doctest::Approx(40.0f));
        CHECK(square->layout.w == doctest::Approx(30.0f));
        CHECK(square->layout.h == doctest::Approx(30.0f));
    }

    TEST_CASE("image reload: reloading a file that broke drops the size without an error event") {
        ImageLoadsFixture f;
        PrimitiveNode *img = f.image(R"({"asset":"wide.bmp"})");
        f.frame();
        CHECK(f.drain().size() == 1);

        const MemoryAssets broken({{"wide.bmp", "this is not an image"}});
        f.loads.reload("wide.bmp");
        f.frame(broken);

        CHECK(img->layout.w == doctest::Approx(0.0f));
        CHECK(img->layout.h == doctest::Approx(0.0f));
        CHECK_FALSE(f.loads.hasPending());
    }
}
