#include <doctest/doctest.h>

#include "field_area_fixture.h"

#include "text_edit/field_layout.h"
#include "text_edit/field_size.h"

#include <optional>
#include <string>

namespace creact::test {
    using namespace creact::text_edit;

    TEST_CASE("field size: a textarea is rows lines tall, 2 by default, and cols characters wide") {
        TextArea a("");
        std::optional<FieldSize> s = fieldIntrinsicSize(a.n, &a.glyphs, 120.0f, true);
        REQUIRE(s);
        CHECK(s->width == doctest::Approx(120.0f));
        CHECK(s->height == doctest::Approx(32.0f));

        a.n.props.set("rows", 5.0);
        s = fieldIntrinsicSize(a.n, &a.glyphs, -1.0f, false);
        REQUIRE(s);
        CHECK(s->height == doctest::Approx(80.0f));
        CHECK(s->width == doctest::Approx(0.0f));

        a.n.props.set("rows", std::string("3"));
        a.n.props.set("cols", 20.0);
        s = fieldIntrinsicSize(a.n, &a.glyphs, -1.0f, false);
        REQUIRE(s);
        CHECK(s->height == doctest::Approx(48.0f));
        CHECK(s->width == doctest::Approx(160.0f));
        s = fieldIntrinsicSize(a.n, &a.glyphs, 100.0f, false);
        REQUIRE(s);
        CHECK(s->width == doctest::Approx(100.0f));

        a.n.props.set("rows", std::string("zero"));
        CHECK(fieldRows(a.n) == 2);
    }

    TEST_CASE("field size: a single-line input has no intrinsic size of its own, unless it sizes to content") {
        TextArea a("abc");
        a.n.editInput().multiline = false;
        CHECK_FALSE(fieldIntrinsicSize(a.n, &a.glyphs, 100.0f, true));

        a.n.props.set("fieldSizing", std::string("content"));
        std::optional<FieldSize> s = fieldIntrinsicSize(a.n, &a.glyphs, -1.0f, false);
        REQUIRE(s);
        CHECK(s->width == doctest::Approx(24.0f + kCaretRoom));
        CHECK(s->height == doctest::Approx(16.0f));
    }

    TEST_CASE("field size: fieldSizing content makes a textarea as tall as its wrapped text") {
        TextArea a("hello world foo\nbar");
        a.n.props.set("fieldSizing", std::string("content"));
        std::optional<FieldSize> s = fieldIntrinsicSize(a.n, &a.glyphs, 80.0f, true);
        REQUIRE(s);
        CHECK(s->height == doctest::Approx(48.0f));

        a.n.paint.textValue.clear();
        s = fieldIntrinsicSize(a.n, &a.glyphs, 80.0f, true);
        REQUIRE(s);
        CHECK(s->height == doctest::Approx(16.0f));
    }
}
