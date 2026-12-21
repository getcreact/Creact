#include <doctest/doctest.h>

#include "draw_opacity_fixture.h"
#include "text_draw_fixtures.h"

#include "render/backend/draw/draw_list.h"
#include "render/style/gradient/gradient_parser.h"

#include <optional>

namespace creact::test {
    TEST_CASE("draw content opacity: text inside a faded parent is premultiplied by the inherited opacity") {
        OpacityTree t;
        PrimitiveNode *parent = t.box(0.5f, kGreen);
        PrimitiveNode *text = t.make(PrimitiveType::Text, 0.5f, parent);
        text->paint.textValue = "A";
        text->paint.textColor = Color{1.0f, 0.5f, 0.0f, 0.8f};
        FixedGlyphSource glyphs;
        const DrawList list = drawnWithOpacity(parent, &glyphs);

        REQUIRE(list.texts().size() == 1);
        checkTint(list.texts()[0], text->paint.textColor, 0.8f * 0.25f);
    }

    TEST_CASE("draw content opacity: a text shadow inside a faded parent carries the inherited opacity") {
        OpacityTree t;
        PrimitiveNode *parent = t.box(0.5f, kGreen);
        PrimitiveNode *text = t.make(PrimitiveType::Text, 1.0f, parent);
        text->paint.textValue = "A";
        ShadowSpec &sh = text->paint.editTextShadow()[0];
        sh.present = true;
        sh.r = 0.4f;
        sh.a = 0.8f;
        FixedGlyphSource glyphs;
        const DrawList list = drawnWithOpacity(parent, &glyphs);

        REQUIRE(list.texts().size() == 2);
        CHECK(list.texts()[0].r == doctest::Approx(0.4f * 0.5f));
        CHECK(list.texts()[0].a == doctest::Approx(0.8f * 0.5f));
    }

    TEST_CASE("draw content opacity: an image tint is premultiplied by alpha times effective opacity") {
        OpacityTree t;
        PrimitiveNode *parent = t.box(0.5f, kGreen);
        PrimitiveNode *image = t.make(PrimitiveType::Image, 0.5f, parent);
        image->editMedia().imageAsset = "a.png";
        image->editMedia().imageTint = Color{1.0f, 0.5f, 0.25f, 0.5f};
        const DrawList list = drawnWithOpacity(parent);

        REQUIRE(list.images().size() == 1);
        checkTint(list.images()[0], image->editMedia().imageTint, 0.5f * 0.25f);
    }

    TEST_CASE("draw content opacity: a drop shadow on an image scales its premultiplied color by the effective opacity") {
        OpacityTree t;
        PrimitiveNode *parent = t.box(0.5f, kGreen);
        PrimitiveNode *image = t.make(PrimitiveType::Image, 1.0f, parent);
        image->editMedia().imageAsset = "a.png";
        ShadowSpec &sh = image->paint.editDecor().filterDropShadow;
        sh.present = true;
        sh.r = 0.3f;
        sh.a = 0.6f;
        const DrawList list = drawnWithOpacity(parent);

        REQUIRE(list.images().size() == 2);
        CHECK(list.images()[0].r == doctest::Approx(0.3f * 0.5f));
        CHECK(list.images()[0].a == doctest::Approx(0.6f * 0.5f));
    }

    TEST_CASE("draw content opacity: a nine-slice inside a faded parent inherits its opacity") {
        OpacityTree t;
        PrimitiveNode *parent = t.box(0.5f, kGreen);
        PrimitiveNode *panel = t.make(PrimitiveType::NineSlice, 1.0f, parent);
        panel->editMedia().imageAsset = "panel.png";
        const DrawList list = drawnWithOpacity(parent);

        REQUIRE_FALSE(list.images().empty());
        for (const ImageInstance &patch: list.images()) checkTint(patch, Color{1, 1, 1, 1}, 0.5f);
    }

    TEST_CASE("draw content opacity: the caret is premultiplied by text alpha times effective opacity") {
        OpacityTree t;
        PrimitiveNode *parent = t.box(0.5f, kGreen);
        PrimitiveNode *input = t.make(PrimitiveType::TextInput, 0.5f, parent);
        input->editInput().focused = true;
        input->paint.textColor = Color{1.0f, 0.5f, 0.0f, 0.5f};
        HalfEmGlyphs glyphs;
        const DrawList list = drawnWithOpacity(parent, &glyphs);

        REQUIRE(list.boxes().size() == 2);
        checkFill(list.boxes().back(), input->paint.textColor, 0.5f * 0.25f);
    }

    TEST_CASE("draw content opacity: a faded box with a uniform gradient fades its stop table, not only its instance") {
        OpacityTree t;
        PrimitiveNode *n = t.box(0.5f, Color{0.0f, 0.0f, 0.0f, 0.0f});
        const std::optional<GradientSpec> gradient = parseGradient("linear-gradient(red, blue, lime, yellow, white)");
        REQUIRE(gradient);
        n->paint.editDecor().backgroundGradient = *gradient;
        const DrawList list = drawnWithOpacity(n);

        REQUIRE(list.gradients().size() == 1);
        CHECK(list.layerCount() == 0);
        const GradientUniforms &g = list.gradients()[0];
        CHECK(g.colors[0][0] == doctest::Approx(0.5f));
        CHECK(g.colors[0][3] == doctest::Approx(0.5f));
        CHECK(g.colors[4][1] == doctest::Approx(0.5f));
    }
}
