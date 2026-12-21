#include "paint_key_fixture.h"

#include "layout/paint/paint_bits.h"
#include "render/primitive_node.h"
#include "render/text_params.h"

#include <doctest/doctest.h>
#include <yoga/Yoga.h>

#include <cstdint>

namespace creact::test {
    TEST_CASE("paint inheritance: clearing fontFamily lets the node inherit from its parent again") {
        PaintKeyFixture f;
        auto *parent = f.with(R"({"fontFamily":"Parent Sans"})");
        auto *child = f.with(R"({"fontFamily":"Child Serif"})");
        f.layout.appendChild(parent, child);

        f.layout.resolveInheritance(parent);
        CHECK(child->paint.fontFamily == "Child Serif");
        CHECK(has(child->paint.explicitMask, PaintBits::FontFamily));

        f.props(child, R"({"fontFamily":null})");
        CHECK(child->paint.fontFamily.empty());
        CHECK_FALSE(has(child->paint.explicitMask, PaintBits::FontFamily));

        f.layout.resolveInheritance(parent);
        CHECK(child->paint.fontFamily == "Parent Sans");
    }

    TEST_CASE("paint inheritance: every inheritable paint key re-inherits once it is cleared") {
        PaintKeyFixture f;
        auto *parent = f.with(R"({"color":"#112233","fontFamily":"Parent Sans","fontSize":40,"fontWeight":700,)"
                              R"("letterSpacing":3,"whiteSpace":"nowrap","textTransform":"uppercase",)"
                              R"("textAlign":"center","lineHeight":2.5,"textShadow":"1px 1px 5px #000000"})");
        auto *child = f.with(R"({"color":"#445566","fontFamily":"Child Serif","fontSize":11,"fontWeight":300,)"
                             R"("letterSpacing":9,"whiteSpace":"normal","textTransform":"none",)"
                             R"("textAlign":"left","lineHeight":1.1,"textShadow":"2px 2px 9px #000000"})");
        f.layout.appendChild(parent, child);

        const PaintBits allInherited = PaintBits::TextColor | PaintBits::FontFamily | PaintBits::FontSize |
                                       PaintBits::FontWeight | PaintBits::LetterSpacing | PaintBits::WhiteSpace |
                                       PaintBits::TextTransform | PaintBits::TextAlign | PaintBits::LineHeight |
                                       PaintBits::TextShadow;

        f.layout.resolveInheritance(parent);
        CHECK(child->paint.explicitMask == allInherited);
        CHECK(child->paint.fontSize == doctest::Approx(11.0f));

        f.props(child, R"({"color":null,"fontFamily":null,"fontSize":null,"fontWeight":null,)"
                       R"("letterSpacing":null,"whiteSpace":null,"textTransform":null,)"
                       R"("textAlign":null,"lineHeight":null,"textShadow":null})");
        CHECK(child->paint.explicitMask == PaintBits::None);

        f.layout.resolveInheritance(parent);
        checkColorEq(child->paint.textColor, parent->paint.textColor);
        CHECK(child->paint.fontFamily == "Parent Sans");
        CHECK(child->paint.fontSize == doctest::Approx(40.0f));
        CHECK(child->paint.fontWeight == 700);
        CHECK(child->paint.letterSpacing == doctest::Approx(3.0f));
        CHECK(child->paint.text.whiteSpace == WhiteSpaceMode::NoWrap);
        CHECK(child->paint.text.transform == TextTransformMode::Uppercase);
        CHECK(child->paint.textAlign == creact::TextAlign::Center);
        CHECK(child->paint.lineHeightUnit == creact::LineHeightUnit::Multiplier);
        CHECK(child->paint.lineHeightValue == doctest::Approx(2.5f));
        CHECK(child->paint.textShadow()[0].blur == doctest::Approx(5.0f));
    }

    TEST_CASE("paint inheritance: a cleared inheritable key falls back to its default at the root") {
        PaintKeyFixture f;
        auto *root = f.with(R"({"fontFamily":"Root Sans","fontSize":31,"fontWeight":800})");
        CHECK(root->paint.fontFamily == "Root Sans");

        f.props(root, R"({"fontFamily":null,"fontSize":null,"fontWeight":null})");
        f.layout.resolveInheritance(root);

        CHECK(root->paint.fontFamily.empty());
        CHECK(root->paint.fontSize == doctest::Approx(kDefaultFontSize));
        CHECK(root->paint.fontWeight == 400);
    }

    TEST_CASE("paint inheritance: text params inherit unless the child sets them") {
        PaintKeyFixture f;
        auto *parent = f.with(R"({})");
        TextParams &pt = parent->paint.text;
        pt.fontStyle = creact::FontSlant::Italic;
        pt.wordBreak = WordBreakMode::BreakAll;
        pt.overflowWrap = OverflowWrapMode::Anywhere;
        pt.hyphens = HyphensMode::Auto;
        pt.tabSize = 24.0f;
        pt.tabSizePx = true;
        pt.wordSpacing = 3.0f;
        pt.textIndent = 10.0f;
        pt.textIndentPercent = true;
        pt.whiteSpace = WhiteSpaceMode::Pre;
        pt.transform = TextTransformMode::Capitalize;

        auto *inheriting = f.with(R"({})");
        auto *own = f.with(R"({})");
        TextParams &ot = own->paint.text;
        ot.explicitMask = TextBits::FontStyle | TextBits::WordBreak | TextBits::OverflowWrap | TextBits::Hyphens |
                          TextBits::TabSize | TextBits::WordSpacing | TextBits::TextIndent;
        own->paint.explicitMask |= PaintBits::WhiteSpace | PaintBits::TextTransform;
        ot.whiteSpace = WhiteSpaceMode::PreLine;
        ot.transform = TextTransformMode::Lowercase;
        f.layout.appendChild(parent, inheriting);
        f.layout.appendChild(parent, own);

        f.layout.resolveInheritance(parent);
        const TextParams &it = inheriting->paint.text;
        CHECK(it.fontStyle == creact::FontSlant::Italic);
        CHECK(it.wordBreak == WordBreakMode::BreakAll);
        CHECK(it.overflowWrap == OverflowWrapMode::Anywhere);
        CHECK(it.hyphens == HyphensMode::Auto);
        CHECK(it.tabSize == doctest::Approx(24.0f));
        CHECK(it.tabSizePx);
        CHECK(it.wordSpacing == doctest::Approx(3.0f));
        CHECK(it.textIndent == doctest::Approx(10.0f));
        CHECK(it.textIndentPercent);
        CHECK(it.whiteSpace == WhiteSpaceMode::Pre);
        CHECK(it.transform == TextTransformMode::Capitalize);

        CHECK(ot.fontStyle == creact::FontSlant::Normal);
        CHECK(ot.wordBreak == WordBreakMode::Normal);
        CHECK(ot.overflowWrap == OverflowWrapMode::Normal);
        CHECK(ot.hyphens == HyphensMode::Manual);
        CHECK(ot.tabSize == doctest::Approx(8.0f));
        CHECK_FALSE(ot.tabSizePx);
        CHECK(ot.wordSpacing == doctest::Approx(0.0f));
        CHECK(ot.textIndent == doctest::Approx(0.0f));
        CHECK_FALSE(ot.textIndentPercent);
        CHECK(ot.whiteSpace == WhiteSpaceMode::PreLine);
        CHECK(ot.transform == TextTransformMode::Lowercase);
    }

    TEST_CASE("paint inheritance: resetting a text key clears its explicit bit so the child inherits again") {
        PaintKeyFixture f;
        PrimitiveNode *parent = f.add(f.root, R"({"textAlignLast":"center","textUnderlineOffset":3,)"
                                              R"("caretColor":"#00ff00"})");
        PrimitiveNode *child = f.add(
            parent, R"({"textAlignLast":"end","textUnderlineOffset":"auto","caretColor":"auto"})", PrimitiveType::Text);
        f.settle();
        const TextParams &t = child->paint.text;
        CHECK(t.alignLast == TextAlignLastMode::End);
        CHECK(t.underlineOffset.kind == DecorationLength::Kind::Auto);
        CHECK_FALSE(t.caretColorSet);
        CHECK(has(t.explicitMask, TextBits::CaretColor));

        f.props(child, R"({"textAlignLast":null,"textUnderlineOffset":null,"caretColor":null})");
        CHECK_FALSE(has(t.explicitMask, TextBits::TextAlignLast | TextBits::UnderlineOffset | TextBits::CaretColor));
        f.settle();
        CHECK(t.alignLast == TextAlignLastMode::Center);
        CHECK(t.underlineOffset.kind == DecorationLength::Kind::Px);
        CHECK(t.underlineOffset.value == doctest::Approx(3.0f));
        CHECK(t.caretColorSet);
        CHECK(t.caretColor.g == doctest::Approx(1.0f));
    }

    TEST_CASE("paint inheritance: an inherited text param change marks the text node for re-measure") {
        PaintKeyFixture f;
        auto *parent = f.add(f.root, R"({})");
        auto *label = f.add(parent, R"({"text":"Hello"})", PrimitiveType::Text);
        f.settle();
        REQUIRE_FALSE(YGNodeIsDirty(label->yoga));

        f.props(parent, R"({"wordSpacing":4})");
        f.layout.resolveInheritance(f.root);
        CHECK(label->paint.text.wordSpacing == doctest::Approx(4.0f));
        CHECK(YGNodeIsDirty(label->yoga));
    }

    TEST_CASE("paint inheritance: a style pass revisits only the subtrees whose props or place in the tree changed") {
        PaintKeyFixture f;
        auto *parent = f.with(R"({"color":"#112233"})");
        auto *changed = f.with(R"({"fontSize":12})");
        auto *untouched = f.with(R"({})");
        f.layout.appendChild(parent, changed);
        f.layout.appendChild(parent, untouched);
        f.layout.resolveInheritance(parent);
        checkColorEq(untouched->paint.textColor, parent->paint.textColor);

        untouched->paint.textColor = Color{1.0f, 0.0f, 0.0f, 1.0f};
        f.props(changed, R"({"fontSize":20})");
        f.layout.resolveInheritance(parent);
        CHECK(untouched->paint.textColor.r == doctest::Approx(1.0f));
        CHECK(changed->paint.fontSize == doctest::Approx(20.0f));

        f.props(parent, R"({"color":"#445566"})");
        f.layout.resolveInheritance(parent);
        checkColorEq(untouched->paint.textColor, parent->paint.textColor);
        checkColorEq(changed->paint.textColor, parent->paint.textColor);
    }
}
