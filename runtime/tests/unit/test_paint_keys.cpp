#include "paint_key_fixture.h"

#include "render/primitive_node.h"

#include <doctest/doctest.h>

namespace creact::test {
    TEST_CASE("paint keys: each key in the table sets its own field") {
        PaintKeyFixture f;

        CHECK(f.with(R"({"opacity":0.25})")->paint.opacity == doctest::Approx(0.25f));
        CHECK(f.with(R"({"zIndex":7})")->paint.zIndex == 7);
        CHECK(f.with(R"({"fontSize":22})")->paint.fontSize == doctest::Approx(22.0f));
        CHECK(f.with(R"({"fontFamily":"Inter"})")->paint.fontFamily == "Inter");
        CHECK(f.with(R"({"fontWeight":"bold"})")->paint.fontWeight == 700);
        CHECK(f.with(R"({"borderWidth":3})")->paint.borderWidth == doctest::Approx(3.0f));
        CHECK(f.with(R"({"caretPos":4})")->editInput().caretPos == 4);
        CHECK(f.with(R"({"focused":true})")->editInput().focused);
        CHECK(f.with(R"({"cursor":"pointer"})")->paint.cursor == "pointer");
        CHECK(f.with(R"({"placeholder":"type here"})")->editInput().placeholder == "type here");
        CHECK(f.with(R"({"whiteSpace":"nowrap"})")->paint.text.whiteSpace == WhiteSpaceMode::NoWrap);
        CHECK(f.with(R"({"textOverflow":"ellipsis"})")->paint.textOverflowEllipsis);
        CHECK(f.with(R"({"textTransform":"uppercase"})")->paint.text.isUppercase());
        CHECK(f.with(R"({"textAlign":"center"})")->paint.textAlign == creact::TextAlign::Center);
        CHECK(f.with(R"({"letterSpacing":2.5})")->paint.letterSpacing == doctest::Approx(2.5f));
        CHECK(f.with(R"({"pointerEvents":"none"})")->pointerEventsNone);

        auto *lineHeight = f.with(R"({"lineHeight":1.5})");
        CHECK(lineHeight->paint.lineHeightUnit == creact::LineHeightUnit::Multiplier);
        CHECK(lineHeight->paint.lineHeightValue == doctest::Approx(1.5f));

        CHECK(f.with(R"({"borderRadius":6})")->paint.borderRadiusBR == doctest::Approx(6.0f));
        CHECK(f.with(R"({"boxShadow":"2px 3px 4px #000000"})")->paint.decor().boxShadow[0].blur ==
              doctest::Approx(4.0f));
        CHECK(f.with(R"({"textShadow":"1px 1px 2px #000000"})")->paint.textShadow()[0].blur == doctest::Approx(2.0f));
        CHECK(f.with(R"J({"filter":"drop-shadow(1px 2px 3px #000000)"})J")->paint.decor().filterDropShadow.blur ==
              doctest::Approx(3.0f));
        CHECK(f.with(R"({"imageTint":"#112233"})")->media().imageTint.r == doctest::Approx(0x11 / 255.0f));
        CHECK(f.with(R"({"placeholderColor":"#445566"})")->editInput().placeholderColor.g ==
              doctest::Approx(0x55 / 255.0f));
        CHECK(f.with(R"({"borderColor":"#778899"})")->paint.borderColor.b == doctest::Approx(0x99 / 255.0f));
    }

    TEST_CASE("paint keys: borderStyle sets the four side styles without touching width or colour") {
        PaintKeyFixture f;
        auto *n = f.with(R"({"borderStyle":"dashed"})");
        CHECK(n->paint.borderWidth == doctest::Approx(0.0f));
        checkColorEq(n->paint.borderColor, Color{0, 0, 0, 0});
        for (const BorderStyle s: n->paint.fx.borderStyle) CHECK(s == BorderStyle::Dashed);
    }

    TEST_CASE("paint keys: keys absent from the table never touch paint") {
        PaintKeyFixture f;
        const PrimitiveNode::Paint fresh;

        for (const char *json:
             {R"({"backgroundcolor":"#ff0000"})", R"({"BackgroundColor":"#ff0000"})",
              R"({"background-color":"#ff0000"})", R"({"backgroundColour":"#ff0000"})", R"({"opacit":0.1})",
              R"({"opacityy":0.1})", R"({"zzzzz":1})", R"({"aaaaa":1})", R"({"asse":"x"})", R"({"zIndexx":9})"}) {
            CAPTURE(json);
            auto *n = f.with(json);
            checkColorEq(n->paint.background, fresh.background);
            checkColorEq(n->paint.textColor, fresh.textColor);
            CHECK(n->paint.opacity == doctest::Approx(fresh.opacity));
            CHECK(n->paint.zIndex == fresh.zIndex);
            CHECK(n->media().imageAsset.empty());
        }
    }

    TEST_CASE("paint keys: lookup finds the first and last keys of the table and nothing beyond them") {
        PaintKeyFixture f;
        CHECK(f.with(R"({"asset":"first.png"})")->media().imageAsset == "first.png");
        CHECK(f.with(R"({"zIndex":-3})")->paint.zIndex == -3);
        CHECK(f.with(R"({"a":1})")->paint.zIndex == 0);
        CHECK(f.with(R"({"zzzzzzzz":1})")->paint.zIndex == 0);
    }

    TEST_CASE("paint keys: a CSS colour name on a non-colour key stays a string") {
        PaintKeyFixture f;

        CHECK(f.with(R"({"fontFamily":"Tan"})")->paint.fontFamily == "Tan");
        CHECK(f.with(R"({"fontFamily":"Plum, Gray, sans-serif"})")->paint.fontFamily == "Plum, Gray, sans-serif");
        CHECK(f.with(R"({"text":"Gray"})")->paint.textValue == "Gray");
        CHECK(f.with(R"({"placeholder":"Tan"})")->editInput().placeholder == "Tan");
        CHECK(f.with(R"({"cursor":"Tan"})")->paint.cursor == "Tan");
        CHECK(f.with(R"({"imageAsset":"Plum"})")->media().imageAsset == "Plum");

        const Color tan = Color::parseCSS("tan").value();
        checkColorEq(f.with(R"({"color":"Tan"})")->paint.textColor, tan);
        checkColorEq(f.with(R"({"backgroundColor":"Tan"})")->paint.background, tan);
        checkColorEq(f.with(R"({"borderTopColor":"Tan"})")->paint.borderTopC, tan);
        checkColorEq(f.with(R"({"placeholderColor":"Tan"})")->editInput().placeholderColor, tan);
        checkColorEq(f.with(R"({"imageTint":"Tan"})")->editMedia().imageTint, tan);
    }

    TEST_CASE("paint keys: the secure and multiline input flags take bools or bool strings") {
        PaintKeyFixture f;
        PrimitiveNode *input = f.with(R"({"secure":true,"multiline":"true"})");
        CHECK(input->editInput().secure);
        CHECK(input->editInput().multiline);

        f.props(input, R"({"secure":"false","multiline":null})");
        CHECK_FALSE(input->editInput().secure);
        CHECK_FALSE(input->editInput().multiline);
    }
}
