#include <doctest/doctest.h>

#include "auto_min_size_fixture.h"

#include "layout/yoga/auto_min_size.h"

#include <yoga/Yoga.h>

#include <cmath>

namespace creact::test {
    TEST_CASE("auto min size: a row item keeps its content width and stays stable") {
        LayoutTree f;
        PrimitiveNode *row = rowOf(f, 200.0f);
        PrimitiveNode *item = itemWithWideChild(f, row);
        f.add(row, R"({"width":100})");
        settleWithAutoMin(f);
        CHECK(item->layout.w == doctest::Approx(300));
        CHECK(item->layoutSpec.autoMin().width == doctest::Approx(300));
        CHECK(std::isnan(item->layoutSpec.autoMin().height));
        CHECK_FALSE(applyAutoMinSizes(f.root));
    }

    TEST_CASE("auto min size: the minimum is removed once the item grows past it") {
        LayoutTree f;
        PrimitiveNode *row = rowOf(f, 200.0f);
        PrimitiveNode *item = itemWithWideChild(f, row, R"({"flexGrow":1})");
        f.add(row, R"({"width":100})");
        settleWithAutoMin(f);
        REQUIRE(item->layoutSpec.autoMin().width == doctest::Approx(300));

        f.props(row, R"({"width":600})");
        settleWithAutoMin(f);
        CHECK(item->layout.w > 300.0f);
        CHECK(std::isnan(item->layoutSpec.autoMin().width));
        CHECK(YGNodeStyleGetMinWidth(item->yoga).unit == YGUnitUndefined);
    }

    TEST_CASE("auto min size: an item that fits sets no minimum until its row gets too narrow") {
        LayoutTree f;
        PrimitiveNode *row = rowOf(f, 400.0f);
        PrimitiveNode *item = itemWithWideChild(f, row);
        f.add(row, R"({"width":50})");
        settleWithAutoMin(f);
        CHECK(item->layout.w == doctest::Approx(300));
        CHECK(std::isnan(item->layoutSpec.autoMin().width));

        f.props(row, R"({"width":200})");
        settleWithAutoMin(f);
        CHECK(item->layout.w == doctest::Approx(300));
        CHECK(item->layoutSpec.autoMin().width == doctest::Approx(300));
    }

    TEST_CASE("auto min size: only containers whose items may have shrunk are checked again") {
        LayoutTree f;
        PrimitiveNode *roomy = rowOf(f, 400.0f);
        itemWithWideChild(f, roomy);
        PrimitiveNode *tight = rowOf(f, 200.0f);
        itemWithWideChild(f, tight);
        PrimitiveNode *flexed = rowOf(f, 400.0f);
        f.add(flexed, R"({"flex":1})");
        settleWithAutoMin(f);
        CHECK_FALSE(roomy->layoutSpec.childrenNeedAutoMin);
        CHECK(tight->layoutSpec.childrenNeedAutoMin);
        CHECK(flexed->layoutSpec.childrenNeedAutoMin);
    }

    TEST_CASE("auto min size: an item alone on a wrapped line keeps its content width") {
        LayoutTree f;
        PrimitiveNode *row = f.add(f.root, R"({"display":"flex","flexWrap":"wrap","width":200})");
        f.add(row, R"({"width":50,"height":10})");
        PrimitiveNode *item = itemWithWideChild(f, row);
        settleWithAutoMin(f);
        CHECK(item->layout.w == doctest::Approx(300));
        CHECK(item->layoutSpec.autoMin().width == doctest::Approx(300));
    }

    TEST_CASE("auto min size: explicit minimums and scroll containers opt out") {
        LayoutTree f;
        PrimitiveNode *row = rowOf(f, 200.0f);
        PrimitiveNode *item = itemWithWideChild(f, row);
        f.add(row, R"({"width":100})");
        settleWithAutoMin(f);
        REQUIRE(item->layoutSpec.autoMin().width == doctest::Approx(300));

        SUBCASE("min-width: 0") {
            f.props(item, R"({"minWidth":0})");
            settleWithAutoMin(f);
            CHECK(item->layout.w < 200.0f);
            CHECK(std::isnan(item->layoutSpec.autoMin().width));
        }

        SUBCASE("overflow: hidden") {
            f.props(item, R"({"overflow":"hidden"})");
            settleWithAutoMin(f);
            CHECK(item->layout.w < 200.0f);
        }

        SUBCASE("overflow: clip keeps the minimum") {
            f.props(item, R"({"overflow":"clip"})");
            settleWithAutoMin(f);
            CHECK(item->layout.w == doctest::Approx(300));
        }

        SUBCASE("a block parent has no flex items") {
            f.props(row, R"({"display":"block"})");
            settleWithAutoMin(f);
            CHECK(std::isnan(item->layoutSpec.autoMin().width));
        }
    }

    TEST_CASE("auto min size: specified and max sizes cap the minimum") {
        LayoutTree f;
        PrimitiveNode *row = rowOf(f, 100.0f);
        PrimitiveNode *sized = itemWithWideChild(f, row, R"({"width":80})");
        PrimitiveNode *capped = itemWithWideChild(f, row, R"({"maxWidth":120})");
        settleWithAutoMin(f);
        CHECK(sized->layout.w == doctest::Approx(80));
        CHECK(capped->layout.w == doctest::Approx(120));
    }

    TEST_CASE("auto min size: flex-shrink 0 only skips items sized by their content") {
        LayoutTree f;
        PrimitiveNode *row = rowOf(f, 200.0f);
        PrimitiveNode *rigid = itemWithWideChild(f, row, R"({"flexShrink":0})");
        settleWithAutoMin(f);
        CHECK(rigid->layout.w == doctest::Approx(300));
        CHECK(std::isnan(rigid->layoutSpec.autoMin().width));

        LayoutTree g;
        PrimitiveNode *split = rowOf(g, 200.0f);
        PrimitiveNode *grown = itemWithWideChild(g, split, R"({"flexGrow":1,"flexShrink":0,"flexBasis":0})");
        g.add(split, R"({"flexGrow":1,"flexShrink":0,"flexBasis":0})");
        settleWithAutoMin(g);
        CHECK(grown->layout.w == doctest::Approx(300));
        CHECK(grown->layoutSpec.autoMin().width == doctest::Approx(300));
    }
}
