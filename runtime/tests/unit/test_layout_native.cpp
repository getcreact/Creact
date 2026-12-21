#include "layout/yoga/layout_defaults.h"
#include "layout_fixture.h"

#include <doctest/doctest.h>
#include <yoga/Yoga.h>

#include <cstdint>
#include <string>

namespace creact::test {
    namespace {
        constexpr uint32_t kNoHandles = 0;

        struct NativeTree : LayoutTree {
            NativeTree() : LayoutTree(kNoHandles, TreeLayout::Native) {}
        };

        float textWidth(LayoutTree &f, const char *text) {
            auto *row = f.add(f.root, R"({"display":"flex","flexDirection":"row","alignItems":"flex-start"})");
            auto *label = f.add(row, std::string(R"({"text":")") + text + R"("})", PrimitiveType::Text);
            f.settle();

            return label->layout.w;
        }
    }

    TEST_CASE("native defaults: an element without display is a flex column that stretches its children") {
        NativeTree f;
        auto *box = f.add(f.root, R"({"width":200,"height":100})");
        auto *a = f.add(box, R"({"height":30})");
        auto *b = f.add(box, R"({"height":90})");
        f.settle();

        CHECK(box->layoutSpec.display == DisplayMode::Flex);
        CHECK(YGNodeStyleGetFlexDirection(box->yoga) == YGFlexDirectionColumn);
        CHECK(a->layout.w == doctest::Approx(200));
        CHECK(b->layout.y == doctest::Approx(30));
        CHECK(b->layout.h == doctest::Approx(90));
    }

    TEST_CASE("native defaults: display flex stays a column, flexDirection alone makes a row") {
        NativeTree f;
        auto *flex = f.add(f.root, R"({"display":"flex","width":200})");
        f.add(flex, R"({"width":40,"height":10})");
        auto *below = f.add(flex, R"({"width":40,"height":10})");
        auto *row = f.add(f.root, R"({"flexDirection":"row","width":200})");
        f.add(row, R"({"width":40,"height":10})");
        auto *beside = f.add(row, R"({"width":40,"height":10})");
        f.settle();

        CHECK(below->layout.x == doctest::Approx(0));
        CHECK(below->layout.y == doctest::Approx(10));
        CHECK(beside->layout.x == doctest::Approx(40));
        CHECK(beside->layout.y == doctest::Approx(row->layout.y));
    }

    TEST_CASE("native defaults: flex items do not shrink unless asked to") {
        NativeTree f;
        auto *row = f.add(f.root, R"({"flexDirection":"row","width":400,"height":50})");
        auto *a = f.add(row, R"({"width":300})");
        auto *b = f.add(row, R"({"width":300})");
        f.settle();

        CHECK(a->layout.w == doctest::Approx(300));
        CHECK(b->layout.x == doctest::Approx(300));
        CHECK(b->layout.w == doctest::Approx(300));

        f.props(a, R"({"flexShrink":1})");
        f.settle();
        CHECK(a->layout.w == doctest::Approx(100));
        CHECK(b->layout.x == doctest::Approx(100));
        CHECK(b->layout.w == doctest::Approx(300));
    }

    TEST_CASE("native defaults: a single flex number grows by that share with no shrink and a zero basis") {
        NativeTree f;
        auto *row = f.add(f.root, R"({"flexDirection":"row","width":300})");
        auto *a = f.add(row, R"({"flex":1})");
        auto *b = f.add(row, R"({"flex":1})");
        f.add(a, R"({"width":40,"height":10})");
        f.add(b, R"({"width":100,"height":10})");
        f.settle();

        CHECK(a->layout.w == doctest::Approx(150));
        CHECK(b->layout.w == doctest::Approx(150));
        CHECK(YGNodeStyleGetFlexShrink(a->yoga) == doctest::Approx(0));
        CHECK(YGNodeStyleGetFlexBasis(a->yoga).unit == YGUnitPoint);
        CHECK(YGNodeStyleGetFlexBasis(a->yoga).value == doctest::Approx(0));

        f.props(a, R"({"flex":0})");
        f.settle();
        CHECK(YGNodeStyleGetFlexBasis(a->yoga).unit == YGUnitAuto);
    }

    TEST_CASE("native defaults: a shrinking flex item has no automatic minimum size") {
        NativeTree f;
        auto *row = f.add(f.root, R"({"flexDirection":"row","width":200,"height":40})");
        auto *item = f.add(row, R"({"flexShrink":1})");
        f.add(item, R"({"width":300,"height":10})");
        auto *other = f.add(row, R"({"width":100})");
        f.settle();

        CHECK(item->layout.w == doctest::Approx(100));
        CHECK(other->layout.w == doctest::Approx(100));
    }

    TEST_CASE("native defaults: border-box by default, content-box on request") {
        NativeTree f;
        auto *box = f.add(f.root, R"({"width":100,"height":50,"padding":10,"borderWidth":2})");
        f.settle();
        CHECK(box->layout.w == doctest::Approx(100));
        CHECK(box->layout.h == doctest::Approx(50));

        f.props(box, R"({"boxSizing":"content-box"})");
        f.settle();
        CHECK(box->layout.w == doctest::Approx(124));
        CHECK(box->layout.h == doctest::Approx(74));

        f.props(box, R"({"boxSizing":null})");
        f.settle();
        CHECK(box->layout.w == doctest::Approx(100));
    }

    TEST_CASE("native defaults: position is relative, so absolute anchors to its parent") {
        NativeTree f;
        auto *outer = f.add(f.root, R"({"width":300,"height":300,"marginLeft":10})");
        auto *inner = f.add(outer, R"({"width":100,"height":100,"marginTop":50})");
        auto *abs = f.add(inner, R"({"position":"absolute","top":0,"right":0,"width":"50%","height":10})");
        f.settle();

        CHECK(inner->layoutSpec.position == PositionMode::Relative);
        CHECK(abs->layout.y == doctest::Approx(50));
        CHECK(abs->layout.w == doctest::Approx(50));
        CHECK(abs->layout.x == doctest::Approx(10 + 100 - 50));

        f.props(inner, R"({"position":"static"})");
        f.settle();
        CHECK(abs->layout.y == doctest::Approx(0));
        CHECK(abs->layout.w == doctest::Approx(150));

        f.props(inner, R"({"position":null})");
        f.settle();
        CHECK(inner->layoutSpec.position == PositionMode::Relative);
        CHECK(abs->layout.y == doctest::Approx(50));
    }

    TEST_CASE("native defaults: resetting display goes back to flex") {
        NativeTree f;
        auto *box = f.add(f.root, R"({"display":"block"})");
        CHECK(box->layoutSpec.display == DisplayMode::Block);

        f.props(box, R"({"display":null})");
        CHECK(box->layoutSpec.display == DisplayMode::Flex);
        CHECK(YGNodeStyleGetFlexDirection(box->yoga) == YGFlexDirectionColumn);
    }

    TEST_CASE("native defaults: white-space is pre-wrap, and a reset returns to it") {
        NativeTree f;
        auto *label = f.add(f.root, R"({"text":"a"})", PrimitiveType::Text);
        CHECK(label->paint.text.whiteSpace == WhiteSpaceMode::PreWrap);

        f.props(label, R"({"whiteSpace":"nowrap"})");
        CHECK(label->paint.text.whiteSpace == WhiteSpaceMode::NoWrap);

        f.props(label, R"({"whiteSpace":null})");
        CHECK(label->paint.text.whiteSpace == WhiteSpaceMode::PreWrap);

        NativeTree spaced;
        LayoutTree web;
        CHECK(textWidth(spaced, "a    b") > textWidth(web, "a    b"));
    }

    TEST_CASE("native defaults: an image without a natural size measures 64x64 until it loads") {
        NativeTree f;
        auto *row = f.add(f.root, R"({"flexDirection":"row","alignItems":"flex-start"})");
        auto *img = f.add(row, "{}", PrimitiveType::Image);
        f.settle();
        CHECK(img->layout.w == doctest::Approx(64));
        CHECK(img->layout.h == doctest::Approx(64));

        img->editMedia().image = {200.0f, 50.0f};
        YGNodeMarkDirty(img->yoga);
        f.settle();
        CHECK(img->layout.w == doctest::Approx(200));
        CHECK(img->layout.h == doctest::Approx(50));

        LayoutTree web;
        auto *webRow = web.add(web.root, R"({"display":"flex","alignItems":"flex-start"})");
        auto *webImg = web.add(webRow, "{}", PrimitiveType::Image);
        web.settle();
        CHECK(webImg->layout.w == doctest::Approx(0));
    }

    TEST_CASE("native defaults: web trees keep the browser defaults") {
        LayoutTree f;
        auto *box = f.add(f.root);
        CHECK_FALSE(usesNativeDefaults(box));
        CHECK(box->layoutSpec.display == DisplayMode::Block);
        CHECK(box->layoutSpec.position == PositionMode::Static);
        CHECK(box->paint.text.whiteSpace == WhiteSpaceMode::Normal);
        CHECK_FALSE(box->layoutSpec.borderBoxSizing);

        NativeTree n;
        CHECK(usesNativeDefaults(n.root));
        CHECK(n.root->layoutSpec.borderBoxSizing);
    }
}
