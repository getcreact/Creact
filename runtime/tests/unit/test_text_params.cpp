#include <doctest/doctest.h>

#include "paint_key_fixture.h"

#include "render/backend/draw/text_decorations.h"
#include "render/text_style.h"

namespace creact::test {
    TEST_CASE("text params: text paint keys parse into the text params") {
        PaintKeyFixture f;
        auto *n = f.with(
            R"({"fontStyle":"italic","whiteSpace":"pre-line","wordBreak":"break-all","overflowWrap":"anywhere",)"
            R"("hyphens":"none","tabSize":"24px","wordSpacing":3,"textIndent":"10%","textAlignLast":"center",)"
            R"("lineClamp":3,"textTransform":"capitalize","textAlign":"justify","caretColor":"#ff0000",)"
            R"("textDecorationLine":"underline line-through","textDecorationStyle":"wavy",)"
            R"("textDecorationColor":"#00ff00","textDecorationThickness":"from-font","textUnderlineOffset":"20%"})");
        const TextParams &t = n->paint.text;
        CHECK(t.fontStyle == FontSlant::Italic);
        CHECK(t.whiteSpace == WhiteSpaceMode::PreLine);
        CHECK(t.wordBreak == WordBreakMode::BreakAll);
        CHECK(t.overflowWrap == OverflowWrapMode::Anywhere);
        CHECK(t.hyphens == HyphensMode::None);
        CHECK(t.tabSize == doctest::Approx(24.0f));
        CHECK(t.tabSizePx);
        CHECK(t.wordSpacing == doctest::Approx(3.0f));
        CHECK(t.textIndentPercent);
        CHECK(t.alignLast == TextAlignLastMode::Center);
        CHECK(t.lineClamp == 3);
        CHECK(t.transform == TextTransformMode::Capitalize);
        CHECK(n->paint.textAlign == TextAlign::Justify);
        CHECK(t.caretColorSet);
        CHECK(t.decoration.lines == (DecorationLines::Underline | DecorationLines::LineThrough));
        CHECK(t.decoration.style == DecorationStyle::Wavy);
        CHECK(t.decoration.colorSet);
        CHECK(t.decoration.thickness.kind == DecorationLength::Kind::FromFont);
        CHECK(t.underlineOffset.kind == DecorationLength::Kind::Percent);

        auto *s = f.with(R"({"textDecoration":"underline dotted rgb(255, 0, 0) 2px","fontStyle":"oblique 10deg"})");
        CHECK(s->paint.text.decoration.lines == DecorationLines::Underline);
        CHECK(s->paint.text.decoration.style == DecorationStyle::Dotted);
        CHECK(s->paint.text.decoration.colorSet);
        CHECK(s->paint.text.decoration.color.r == doctest::Approx(1.0f));
        CHECK(s->paint.text.decoration.thickness.value == doctest::Approx(2.0f));
        CHECK(s->paint.text.fontStyle == FontSlant::Oblique);

        auto *none = f.with(R"({"textDecoration":"none","caretColor":"auto","textDecorationColor":"currentColor"})");
        CHECK(none->paint.text.decoration.lines == DecorationLines::None);
        CHECK_FALSE(none->paint.text.caretColorSet);
        CHECK_FALSE(none->paint.text.decoration.colorSet);
    }

    TEST_CASE("text params: bolder/lighter resolve against the parent weight") {
        PaintKeyFixture f;
        auto *parent = f.with(R"({"fontWeight":300})");
        auto *bolder = f.with(R"({"fontWeight":"bolder"})");
        auto *lighter = f.with(R"({"fontWeight":"lighter"})");
        auto *deeper = f.with(R"({"fontWeight":"bolder"})");
        f.layout.appendChild(parent, bolder);
        f.layout.appendChild(parent, lighter);
        f.layout.appendChild(bolder, deeper);
        f.layout.resolveInheritance(parent);
        CHECK(bolder->paint.fontWeight == 400);
        CHECK(lighter->paint.fontWeight == 100);
        CHECK(deeper->paint.fontWeight == 700);
    }

    TEST_CASE("text params: text params inherit; decorations propagate with the declaring colour") {
        PaintKeyFixture f;
        auto *parent = f.with(R"({"color":"#ff0000","fontStyle":"italic","wordSpacing":2,"caretColor":"#00ff00",)"
                              R"("textDecorationLine":"line-through"})");
        auto *child = f.with(R"({"color":"#0000ff","textDecorationLine":"underline","textDecorationColor":"#ffffff"})");
        auto *grandchild = f.add(nullptr, R"({})", PrimitiveType::Text);
        auto *floating = f.add(nullptr, R"({"position":"absolute"})", PrimitiveType::Text);
        f.layout.appendChild(parent, child);
        f.layout.appendChild(child, grandchild);
        f.layout.appendChild(parent, floating);
        f.layout.resolveInheritance(parent);

        CHECK(child->paint.text.fontStyle == FontSlant::Italic);
        CHECK(grandchild->paint.text.wordSpacing == doctest::Approx(2.0f));
        CHECK(grandchild->paint.text.caretColorSet);
        REQUIRE(grandchild->paint.text.appliedCount == 2);
        const AppliedDecoration &first = grandchild->paint.text.applied()[0];
        CHECK(first.lines == DecorationLines::LineThrough);
        CHECK(first.color.r == doctest::Approx(1.0f));
        CHECK(first.color.b == doctest::Approx(0.0f));
        CHECK(grandchild->paint.text.applied()[1].lines == DecorationLines::Underline);
        CHECK(grandchild->paint.text.applied()[1].color.g == doctest::Approx(1.0f));
        CHECK(floating->paint.text.appliedCount == 0);
    }
}
