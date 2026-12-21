#include "paint_warning_fixture.h"

#include "render/primitive_node.h"
#include "render/text_params.h"

#include <doctest/doctest.h>

namespace creact::test {
    TEST_CASE("paint text decoration keys: the text-decoration shorthand replaces the whole spec") {
        PaintWarningFixture f;
        PrimitiveNode *n = f.with(R"json({"textDecoration":"underline dotted 2px rgb(255, 0, 0)"})json");
        const TextDecorationSpec &d = n->paint.text.decoration;
        CHECK(d.lines == DecorationLines::Underline);
        CHECK(d.style == DecorationStyle::Dotted);
        CHECK(d.thickness.kind == DecorationLength::Kind::Px);
        CHECK(d.thickness.value == doctest::Approx(2.0f));
        CHECK(d.colorSet);
        checkColorEq(d.color, Color{1.0f, 0.0f, 0.0f, 1.0f});

        f.props(n, R"({"textDecoration":"UNDERLINE overline"})");
        CHECK(d.lines == (DecorationLines::Underline | DecorationLines::Overline));
        CHECK(d.style == DecorationStyle::Solid);
        CHECK_FALSE(d.colorSet);
        CHECK(d.thickness.kind == DecorationLength::Kind::Auto);

        f.props(n, R"({"textDecoration":"underline currentcolor"})");
        CHECK_FALSE(d.colorSet);
        f.props(n, R"({"textDecoration":"line-through from-font"})");
        CHECK(d.lines == DecorationLines::LineThrough);
        CHECK(d.thickness.kind == DecorationLength::Kind::FromFont);
        f.props(n, R"({"textDecoration":"none"})");
        CHECK(d.lines == DecorationLines::None);
        CHECK(f.log.all().empty());
    }

    TEST_CASE("paint text decoration keys: an unknown word resets the lines and warns in the shorthand and the longhand") {
        PaintWarningFixture f;
        PrimitiveNode *n = f.with(R"({"textDecoration":"underline"})");
        const TextDecorationSpec &d = n->paint.text.decoration;

        f.props(n, R"({"textDecoration":"underline sparkly"})");
        CHECK(d.lines == DecorationLines::None);
        CHECK(f.log.contains("textDecoration"));
        f.props(n, R"({"textDecorationLine":"underline blink"})");
        CHECK(d.lines == DecorationLines::Underline);
        f.props(n, R"({"textDecorationLine":"undreline"})");
        CHECK(d.lines == DecorationLines::None);
        CHECK(f.log.contains("textDecorationLine"));
    }

    TEST_CASE("paint text decoration keys: decorations apply to in-flow descendants, at most four deep") {
        PaintWarningFixture f;
        PrimitiveNode *underlined = f.add(f.root, R"({"textDecorationLine":"underline"})");
        PrimitiveNode *child = f.add(underlined, R"({})", PrimitiveType::Text);
        PrimitiveNode *floating = f.add(underlined, R"({"position":"absolute"})", PrimitiveType::Text);
        PrimitiveNode *deepest = f.root;
        for (int i = 0; i < 5; ++i) deepest = f.add(deepest, R"({"textDecorationLine":"overline"})");
        f.settle();

        CHECK(child->paint.text.appliedCount == 1);
        CHECK(child->paint.text.applied()[0].lines == DecorationLines::Underline);
        CHECK(floating->paint.text.appliedCount == 0);
        CHECK(deepest->paint.text.appliedCount == kMaxAppliedDecorations);
    }
}
