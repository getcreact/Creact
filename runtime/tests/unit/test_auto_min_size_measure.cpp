#include <doctest/doctest.h>

#include "auto_min_size_fixture.h"

#include "layout/yoga/auto_min_size.h"

#include <yoga/Yoga.h>

#include <cmath>
#include <string>

namespace creact::test {
    namespace {
        struct TextItem {
            float autoMin;
            float width;
            bool stable;
        };

        TextItem textItem(const std::string &props) {
            LayoutTree f;
            PrimitiveNode *row = rowOf(f, 10.0f);
            PrimitiveNode *text = f.add(row, props, PrimitiveType::Text);
            settleWithAutoMin(f);

            return TextItem{text->layoutSpec.autoMin().width, text->layout.w, !applyAutoMinSizes(f.root)};
        }
    }

    TEST_CASE("auto min size: a column container applies it to the height") {
        LayoutTree f;
        PrimitiveNode *column = f.add(f.root,
                                      R"({"display":"flex","flexDirection":"column","width":100,"height":100})");
        PrimitiveNode *item = f.add(column);
        f.add(item, R"({"width":10,"height":300})");
        f.add(column, R"({"height":50})");
        settleWithAutoMin(f);
        CHECK(item->layout.h == doctest::Approx(300));
        CHECK(item->layoutSpec.autoMin().height == doctest::Approx(300));
        CHECK(std::isnan(item->layoutSpec.autoMin().width));
    }

    TEST_CASE("auto min size: padding counts, content-box writes the content size to yoga") {
        LayoutTree f;
        PrimitiveNode *row = rowOf(f, 20.0f);
        PrimitiveNode *border = f.add(row, R"({"padding":10})");
        f.add(border, R"({"width":120,"height":10})");
        PrimitiveNode *content = f.add(row, R"({"padding":10,"boxSizing":"content-box"})");
        f.add(content, R"({"width":120,"height":10})");
        settleWithAutoMin(f);
        CHECK(border->layoutSpec.autoMin().width == doctest::Approx(140));
        CHECK(border->layout.w == doctest::Approx(140));
        CHECK(content->layoutSpec.autoMin().width == doctest::Approx(140));
        CHECK(YGNodeStyleGetMinWidth(content->yoga).value == doctest::Approx(120));
    }

    TEST_CASE("auto min size: only in-flow children contribute, contents is looked through") {
        LayoutTree f;
        PrimitiveNode *row = rowOf(f, 20.0f);
        PrimitiveNode *item = f.add(row);
        f.add(item, R"({"width":300,"height":10,"position":"absolute"})");
        f.add(item, R"({"width":250,"height":10,"display":"none"})");
        PrimitiveNode *wrapper = f.add(item, R"({"display":"contents"})");
        f.add(wrapper, R"({"width":80,"height":10})");
        settleWithAutoMin(f);
        CHECK(item->layoutSpec.autoMin().width == doctest::Approx(80));
    }

    TEST_CASE("auto min size: gaps count along a single line, wrapping takes the widest child") {
        LayoutTree f;
        PrimitiveNode *row = rowOf(f, 20.0f);
        PrimitiveNode *line = f.add(row, R"({"display":"flex","gap":10})");
        f.add(line, R"({"width":50,"height":10})");
        f.add(line, R"({"width":70,"height":10})");
        PrimitiveNode *wrapping = f.add(row, R"({"display":"flex","flexWrap":"wrap","gap":10})");
        f.add(wrapping, R"({"width":50,"height":10})");
        f.add(wrapping, R"({"width":70,"height":10})");
        settleWithAutoMin(f);
        CHECK(line->layoutSpec.autoMin().width == doctest::Approx(130));
        CHECK(wrapping->layoutSpec.autoMin().width == doctest::Approx(70));
    }

    TEST_CASE("auto min size: text uses its longest unbreakable line") {
        const float normal = textItem(R"({"text":"aaaa bb"})").autoMin;
        REQUIRE(normal > 0.0f);
        CHECK(textItem(R"({"text":"aaaa bb","overflowWrap":"break-word"})").autoMin == doctest::Approx(normal));
        CHECK(textItem(R"({"text":"aaaa bb","overflowWrap":"anywhere"})").autoMin < normal / 2.0f);
        const TextItem nowrap = textItem(R"({"text":"aaaa bb","whiteSpace":"nowrap"})");
        CHECK(nowrap.width > normal * 1.5f);
        CHECK(nowrap.autoMin > normal * 1.5f);
        CHECK(nowrap.stable);
    }
}
