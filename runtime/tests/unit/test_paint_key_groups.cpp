#include "paint_key_fixture.h"

#include "render/primitive_node.h"

#include <doctest/doctest.h>

#include <cstdint>
#include <string>

namespace creact::test {
    namespace {
        using Paint = PrimitiveNode::Paint;

        std::string propJson(const char *key, const std::string &value) {
            return std::string("{\"") + key + "\":" + value + "}";
        }
    }

    TEST_CASE("paint key groups: background and backgroundColor set the background colour") {
        PaintKeyFixture f;
        const Color expect = Color::parseCSS("#204080").value();

        for (const char *key: {"background", "backgroundColor"}) {
            CAPTURE(key);
            auto *colored = f.with(propJson(key, R"("#204080")"));
            checkColorEq(colored->paint.background, expect);
            CHECK_FALSE(has(colored->paint.currentColorMask, Paint::CurrentColor::Background));
        }
    }

    TEST_CASE("paint key groups: a colour in backgroundImage is ignored") {
        PaintKeyFixture f;
        auto *colored = f.with(propJson("backgroundImage", R"("#204080")"));
        checkColorEq(colored->paint.background, Color{0, 0, 0, 0});
    }

    TEST_CASE("paint key groups: background, backgroundColor and backgroundImage all take currentColor and gradients") {
        PaintKeyFixture f;

        for (const char *key: {"background", "backgroundColor", "backgroundImage"}) {
            CAPTURE(key);
            auto *current = f.with(propJson(key, R"("currentColor")"));
            CHECK(has(current->paint.currentColorMask, Paint::CurrentColor::Background));

            auto *gradient = f.with(propJson(key, R"J("linear-gradient(90deg, #ff0000, #0000ff)")J"));
            CHECK(gradient->paint.decor().backgroundGradient.valid());
            checkColorEq(gradient->paint.background, Color{0, 0, 0, 0});
        }
    }

    TEST_CASE("paint key groups: clearing a background colour clears its currentColor flag too") {
        PaintKeyFixture f;

        for (const char *key: {"background", "backgroundColor", "backgroundImage"}) {
            CAPTURE(key);
            auto *n = f.with(propJson(key, R"("currentColor")"));
            REQUIRE(has(n->paint.currentColorMask, Paint::CurrentColor::Background));

            f.props(n, propJson(key, "null"));
            CHECK_FALSE(has(n->paint.currentColorMask, Paint::CurrentColor::Background));
            checkColorEq(n->paint.background, Color{0, 0, 0, 0});
        }
    }

    TEST_CASE("paint key groups: color and textColor both set the text colour") {
        PaintKeyFixture f;
        const Color expect = Color::parseCSS("#abcdef").value();
        checkColorEq(f.with(R"({"color":"#abcdef"})")->paint.textColor, expect);
        checkColorEq(f.with(R"({"textColor":"#abcdef"})")->paint.textColor, expect);
    }

    TEST_CASE("paint key groups: each corner radius key sets only its own corner and null clears it") {
        PaintKeyFixture f;

        struct Corner {
            const char *key;
            float Paint::*field;
        };
        const Corner corners[] = {
            {"borderTopLeftRadius", &Paint::borderRadiusTL},
            {"borderTopRightRadius", &Paint::borderRadiusTR},
            {"borderBottomRightRadius", &Paint::borderRadiusBR},
            {"borderBottomLeftRadius", &Paint::borderRadiusBL},
        };

        for (const Corner &c: corners) {
            CAPTURE(c.key);
            auto *n = f.with(propJson(c.key, "9"));
            CHECK(n->paint.*(c.field) == doctest::Approx(9.0f));
            int nonZero = 0;
            for (const Corner &other: corners) {
                if (n->paint.*(other.field) != 0.0f) ++nonZero;
            }
            CHECK(nonZero == 1);

            auto *cleared = f.with(propJson(c.key, "null"));
            CHECK(cleared->paint.*(c.field) == doctest::Approx(0.0f));
        }
    }

    TEST_CASE("paint key groups: each border side width key sets only its own side and null unsets it") {
        PaintKeyFixture f;

        struct Side {
            const char *key;
            float Paint::*field;
        };
        const Side sides[] = {
            {"borderTopWidth", &Paint::borderTopW},
            {"borderRightWidth", &Paint::borderRightW},
            {"borderBottomWidth", &Paint::borderBottomW},
            {"borderLeftWidth", &Paint::borderLeftW},
        };

        for (const Side &s: sides) {
            CAPTURE(s.key);
            auto *n = f.with(propJson(s.key, "5"));
            CHECK(n->paint.*(s.field) == doctest::Approx(5.0f));
            int set = 0;
            for (const Side &other: sides) {
                if (n->paint.*(other.field) != -1.0f) ++set;
            }
            CHECK(set == 1);

            auto *cleared = f.with(propJson(s.key, "null"));
            CHECK(cleared->paint.*(s.field) == doctest::Approx(-1.0f));
        }
    }

    TEST_CASE("paint key groups: each border side colour key sets its own colour and flags") {
        PaintKeyFixture f;

        struct Side {
            const char *key;
            Color Paint::*field;
            Paint::CurrentColor currentColorBit;
            Paint::BorderSideColor setBit;
        };
        const Side sides[] = {
            {"borderTopColor", &Paint::borderTopC, Paint::CurrentColor::BorderTopColor, Paint::BorderSideColor::Top},
            {"borderRightColor", &Paint::borderRightC, Paint::CurrentColor::BorderRightColor,
             Paint::BorderSideColor::Right},
            {"borderBottomColor", &Paint::borderBottomC, Paint::CurrentColor::BorderBottomColor,
             Paint::BorderSideColor::Bottom},
            {"borderLeftColor", &Paint::borderLeftC, Paint::CurrentColor::BorderLeftColor,
             Paint::BorderSideColor::Left},
        };

        const Color expect = Color::parseCSS("#123456").value();

        for (const Side &s: sides) {
            CAPTURE(s.key);
            auto *n = f.with(propJson(s.key, R"("#123456")"));
            checkColorEq(n->paint.*(s.field), expect);
            CHECK(n->paint.borderSideColorSet == s.setBit);
            CHECK_FALSE(has(n->paint.currentColorMask, s.currentColorBit));

            auto *current = f.with(propJson(s.key, R"("currentColor")"));
            CHECK(has(current->paint.currentColorMask, s.currentColorBit));
            CHECK(has(current->paint.borderSideColorSet, s.setBit));

            auto *cleared = f.with(propJson(s.key, "null"));
            checkColorEq(cleared->paint.*(s.field), Color{0, 0, 0, 0});
            CHECK_FALSE(has(cleared->paint.borderSideColorSet, s.setBit));
        }
    }

    TEST_CASE("paint key groups: textValue, text and value all set the text") {
        PaintKeyFixture f;
        CHECK(f.with(R"({"textValue":"hello"})")->paint.textValue == "hello");
        CHECK(f.with(R"({"text":"hello"})")->paint.textValue == "hello");
        CHECK(f.with(R"({"value":"hello"})")->paint.textValue == "hello");
    }

    TEST_CASE("paint key groups: imageAsset, src and asset all set the image asset") {
        PaintKeyFixture f;
        CHECK(f.with(R"({"imageAsset":"logo.png"})")->media().imageAsset == "logo.png");
        CHECK(f.with(R"({"src":"logo.png"})")->media().imageAsset == "logo.png");
        CHECK(f.with(R"({"asset":"logo.png"})")->media().imageAsset == "logo.png");
    }

    TEST_CASE("paint key groups: uv, slices and assetSize each fill their own media fields") {
        PaintKeyFixture f;

        auto *uv = f.with(R"({"uv":[0.25,0.5,0.75,1.0]})");
        CHECK(uv->media().uvX == doctest::Approx(0.25f));
        CHECK(uv->media().uvY == doctest::Approx(0.5f));
        CHECK(uv->media().uvW == doctest::Approx(0.5f));
        CHECK(uv->media().uvH == doctest::Approx(0.5f));

        auto *slices = f.with(R"({"slices":[1,2,3,4]})");
        CHECK(slices->media().sliceTop == doctest::Approx(1.0f));
        CHECK(slices->media().sliceRight == doctest::Approx(2.0f));
        CHECK(slices->media().sliceBottom == doctest::Approx(3.0f));
        CHECK(slices->media().sliceLeft == doctest::Approx(4.0f));

        auto *size = f.with(R"({"assetSize":[64,32]})");
        CHECK(size->media().assetW == doctest::Approx(64.0f));
        CHECK(size->media().assetH == doctest::Approx(32.0f));

        auto *reset = f.with(R"({"uv":null,"slices":null,"assetSize":null})");
        CHECK(reset->media().uvX == doctest::Approx(0.0f));
        CHECK(reset->media().uvW == doctest::Approx(1.0f));
        CHECK(reset->media().sliceTop == doctest::Approx(0.0f));
        CHECK(reset->media().assetW == doctest::Approx(0.0f));
    }
}
