#include <doctest/doctest.h>

#include "paint_key_fixture.h"

#include "render/backend/draw/draw_list.h"
#include "render/style/blend_mode.h"

#include <algorithm>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace creact::test {
    namespace {
        struct Pixel {
            float r, g, b, a;
        };

        float factor(BlendFactor f, float srcChannel, float srcAlpha, float dstChannel) {
            switch (f) {
                case BlendFactor::One: return 1.0f;
                case BlendFactor::OneMinusSrcAlpha: return 1.0f - srcAlpha;
                case BlendFactor::OneMinusSrcColor: return 1.0f - srcChannel;
                case BlendFactor::DstColor: return dstChannel;
            }

            return 0.0f;
        }

        float channel(const BlendEquation &eq, float src, float srcAlpha, float dst) {
            const float out = src * factor(eq.srcColor, src, srcAlpha, dst) +
                              dst * factor(eq.dstColor, src, srcAlpha, dst);

            return std::min(out, 1.0f);
        }

        Pixel blend(BlendMode mode, Pixel src, Pixel dst) {
            const BlendEquation eq = creact::blendEquation(mode);
            const float alpha = std::min(src.a * factor(eq.srcAlpha, src.a, src.a, dst.a) +
                                             dst.a * factor(eq.dstAlpha, src.a, src.a, dst.a),
                                         1.0f);

            return Pixel{
                channel(eq, src.r, src.a, dst.r), channel(eq, src.g, src.a, dst.g), channel(eq, src.b, src.a, dst.b),
                alpha
            };
        }

        Pixel premultiply(float r, float g, float b, float a) {
            return Pixel{r * a, g * a, b * a, a};
        }

        PrimitiveNode *image(std::vector<PrimitiveNode> &pool, float x, BlendMode mode) {
            PrimitiveNode &n = pool.emplace_back();
            n.type = PrimitiveType::Image;
            n.layout.x = x;
            n.layout.w = 10;
            n.layout.h = 10;
            n.editMedia().imageAsset = "logo.png";
            n.paint.blendMode = mode;

            return &n;
        }

        PrimitiveNode &rootOf(std::vector<PrimitiveNode> &pool) {
            PrimitiveNode &root = pool.emplace_back();
            root.layout.w = 100;
            root.layout.h = 100;

            return root;
        }

        std::vector<std::pair<size_t, BlendMode>> imageDraws(PrimitiveNode &root) {
            const DrawList::TextureResolver resolver = [](std::string_view) -> void * {
                return reinterpret_cast<void *>(uintptr_t(0x20));
            };
            DrawList list;
            list.build(&root, resolver, nullptr, 1.0f);

            std::vector<std::pair<size_t, BlendMode>> images;
            for (const creact::DrawCmd &cmd: list.commands()) {
                if (cmd.kind == DrawKind::Image) images.emplace_back(cmd.instanceCount, cmd.blend);
            }

            return images;
        }
    }

    TEST_CASE("blend mode: the keywords parse, anything else does not") {
        CHECK(creact::parseBlendMode("screen") == BlendMode::Screen);
        CHECK(creact::parseBlendMode("  Multiply ") == BlendMode::Multiply);
        CHECK(creact::parseBlendMode("plus-lighter") == BlendMode::PlusLighter);
        CHECK(creact::parseBlendMode("normal") == BlendMode::Normal);

        CHECK_FALSE(creact::parseBlendMode("darkest"));
        CHECK_FALSE(creact::parseBlendMode(""));
        CHECK_FALSE(creact::parseBlendMode("screen screen"));
    }

    TEST_CASE("blend mode: mixBlendMode is a paint key and resets to normal") {
        PaintKeyFixture f;
        PrimitiveNode *n = f.with(R"({"mixBlendMode":"screen"})");
        CHECK(n->paint.blendMode == BlendMode::Screen);

        f.props(n, R"({"mixBlendMode":"plus-lighter"})");
        CHECK(n->paint.blendMode == BlendMode::PlusLighter);

        f.props(n, R"({"mixBlendMode":"color-dodge"})");
        CHECK(n->paint.blendMode == BlendMode::ColorDodge);

        f.props(n, R"({"mixBlendMode":"no-such-mode"})");
        CHECK(n->paint.blendMode == BlendMode::Normal);

        f.props(n, R"({"mixBlendMode":"multiply"})");
        f.props(n, R"({"mixBlendMode":null})");
        CHECK(n->paint.blendMode == BlendMode::Normal);
    }

    TEST_CASE("blend mode: the fixed-function equations match the CSS formulas over an opaque backdrop") {
        const Pixel backdrops[] = {{0.0f, 0.0f, 0.0f, 1.0f}, {0.25f, 0.5f, 0.75f, 1.0f}, {1.0f, 1.0f, 1.0f, 1.0f}};
        const Pixel sources[] = {
            premultiply(0.0f, 0.0f, 0.0f, 1.0f), premultiply(0.8f, 0.4f, 0.2f, 1.0f),
            premultiply(0.8f, 0.4f, 0.2f, 0.5f), premultiply(0.3f, 0.6f, 0.9f, 0.0f)
        };
        for (const Pixel &cb: backdrops) {
            for (const Pixel &cs: sources) {
                const Pixel normal = blend(BlendMode::Normal, cs, cb);
                CHECK(normal.r == doctest::Approx(cs.r + cb.r * (1.0f - cs.a)));
                CHECK(normal.a == doctest::Approx(1.0f));

                const Pixel screen = blend(BlendMode::Screen, cs, cb);
                CHECK(screen.r == doctest::Approx(cs.r + cb.r - cs.r * cb.r));
                CHECK(screen.b == doctest::Approx(cs.b + cb.b - cs.b * cb.b));
                CHECK(screen.a == doctest::Approx(1.0f));

                const Pixel multiply = blend(BlendMode::Multiply, cs, cb);
                CHECK(multiply.g == doctest::Approx(cs.g * cb.g + cb.g * (1.0f - cs.a)));
                CHECK(multiply.a == doctest::Approx(1.0f));

                const Pixel plus = blend(BlendMode::PlusLighter, cs, cb);
                CHECK(plus.r == doctest::Approx(std::min(cs.r + cb.r, 1.0f)));
                CHECK(plus.a == doctest::Approx(1.0f));
            }
        }
    }

    TEST_CASE("blend mode: screening black leaves the backdrop unchanged") {
        const Pixel black = premultiply(0.0f, 0.0f, 0.0f, 1.0f);
        const Pixel scene{0.1f, 0.2f, 0.3f, 1.0f};
        const Pixel keyed = blend(BlendMode::Screen, black, scene);
        CHECK(keyed.r == doctest::Approx(scene.r));
        CHECK(keyed.g == doctest::Approx(scene.g));
        CHECK(keyed.b == doctest::Approx(scene.b));
    }

    TEST_CASE("blend mode: image draws only batch with images of the same blend mode") {
        std::vector<PrimitiveNode> pool;
        pool.reserve(8);
        PrimitiveNode &root = rootOf(pool);
        root.children = {
            image(pool, 0, BlendMode::Screen), image(pool, 10, BlendMode::Screen), image(pool, 20, BlendMode::Normal),
            image(pool, 30, BlendMode::Multiply)
        };

        const std::vector<std::pair<size_t, BlendMode>> images = imageDraws(root);
        REQUIRE(images.size() == 3);
        CHECK(images[0] == std::make_pair(size_t(2), BlendMode::Screen));
        CHECK(images[1] == std::make_pair(size_t(1), BlendMode::Normal));
        CHECK(images[2] == std::make_pair(size_t(1), BlendMode::Multiply));
    }

    TEST_CASE("blend mode: every nine-slice patch blends, a drop shadow does not") {
        std::vector<PrimitiveNode> pool;
        pool.reserve(4);
        PrimitiveNode &root = rootOf(pool);
        PrimitiveNode *sliced = image(pool, 0, BlendMode::Screen);
        sliced->type = PrimitiveType::NineSlice;
        sliced->layout.w = 40;
        sliced->layout.h = 40;
        MediaState &slices = sliced->editMedia();
        slices.sliceTop = slices.sliceRight = slices.sliceBottom = slices.sliceLeft = 4;
        PrimitiveNode *shadowed = image(pool, 50, BlendMode::PlusLighter);
        shadowed->paint.editDecor().filterDropShadow.present = true;
        shadowed->paint.editDecor().filterDropShadow.a = 1.0f;
        root.children = {sliced, shadowed};

        const std::vector<std::pair<size_t, BlendMode>> images = imageDraws(root);
        REQUIRE(images.size() == 3);
        CHECK(images[0] == std::make_pair(size_t(9), BlendMode::Screen));
        CHECK(images[1] == std::make_pair(size_t(1), BlendMode::Normal));
        CHECK(images[2] == std::make_pair(size_t(1), BlendMode::PlusLighter));
    }
}
