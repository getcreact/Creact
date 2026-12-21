#include <doctest/doctest.h>

#include "text_span_fixture.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace creact::test {
    namespace {
        std::vector<const BoxInstance *> boxesFilled(const DrawList &list, float r, float g, float b) {
            std::vector<const BoxInstance *> out;
            for (const BoxInstance &box: list.boxes()) {
                const bool same = std::fabs(box.fillR - r) < 1e-3f && std::fabs(box.fillG - g) < 1e-3f &&
                                  std::fabs(box.fillB - b) < 1e-3f;
                if (same && box.fillA > 0.0f) out.push_back(&box);
            }

            return out;
        }
    }

    TEST_CASE("text spans: draw output has per-run fonts, colours, decorations and backgrounds") {
        LayoutTree t(1);
        SpanFixture f(t.layout);
        PrimitiveNode *span = t.add(nullptr,
                                    R"({"fontSize":20,"color":"#ff0000","backgroundColor":"#0000ff",)"
                                    R"("textDecorationLine":"underline"})",
                                    PrimitiveType::Text);
        PrimitiveNode *text = owner(t, R"({"text":"ab cd","fontSize":10,"color":"#ffffff"})",
                                    runsOf({{span->handle, -1, 3, 5}}));
        t.settle();
        REQUIRE(text->layout.h == doctest::Approx(20.0f));

        DrawList list;
        list.build(t.root, nullResolver, &f.glyphs, 1.0f);
        const auto &glyphs = list.texts();
        REQUIRE(glyphs.size() == 5);
        for (size_t i = 0; i < 3; ++i) {
            CHECK(sameColor(glyphs[i], 1, 1, 1));
            CHECK(glyphs[i].h == doctest::Approx(5.0f));
            CHECK(glyphs[i].y == doctest::Approx(8.0f));
        }

        for (size_t i = 3; i < 5; ++i) {
            CHECK(sameColor(glyphs[i], 1, 0, 0));
            CHECK(glyphs[i].h == doctest::Approx(10.0f));
            CHECK(glyphs[i].y == doctest::Approx(0.0f));
        }

        CHECK(glyphs[3].x == doctest::Approx(12.5f).epsilon(0.05));

        const BoxInstance *background = nullptr;
        const BoxInstance *underline = nullptr;
        for (const BoxInstance &b: list.boxes()) {
            if (b.fillB > 0.9f && b.fillR < 0.1f) background = &b;

            if (b.fillR > 0.9f && b.fillB < 0.1f) underline = &b;
        }

        REQUIRE(background);
        CHECK(background->x == doctest::Approx(12.5f));
        CHECK(background->w == doctest::Approx(20.0f));
        CHECK(background->y == doctest::Approx(0.0f));
        CHECK(background->h == doctest::Approx(20.0f));
        REQUIRE(underline);
        CHECK(underline->x == doctest::Approx(12.5f));
        CHECK(underline->w == doctest::Approx(20.0f));
        CHECK(underline->y > 16.0f);

        const auto &cmds = list.commands();
        const auto isText = [](const DrawCmd &c) { return c.kind == DrawKind::Text; };
        REQUIRE(std::find_if(cmds.begin(), cmds.end(), isText) != cmds.end());
        CHECK(cmds.front().kind == DrawKind::Box);
    }

    TEST_CASE("text spans: an outer span's background runs behind its nested spans in one box") {
        LayoutTree t(1);
        SpanFixture f(t.layout);
        PrimitiveNode *outer = t.add(nullptr, R"({"backgroundColor":"#0000ff"})", PrimitiveType::Text);
        PrimitiveNode *inner = t.add(nullptr, R"({"color":"#ff0000"})", PrimitiveType::Text);
        PrimitiveNode *text = owner(t, R"({"text":"xx abcde yy","fontSize":10})",
                                    runsOf({{outer->handle, -1, 3, 8}, {inner->handle, 0, 5, 6}}));
        t.settle();
        REQUIRE(text->paint.text.spans.size() == 2);

        DrawList list;
        list.build(t.root, nullResolver, &f.glyphs, 1.0f);
        const auto blue = boxesFilled(list, 0, 0, 1);
        REQUIRE(blue.size() == 1);
        CHECK(blue[0]->x == doctest::Approx(12.5f));
        CHECK(blue[0]->w == doctest::Approx(25.0f));
        CHECK(blue[0]->h == doctest::Approx(10.0f));
    }

    TEST_CASE("text spans: styled text without span backgrounds draws no boxes") {
        LayoutTree t(1);
        SpanFixture f(t.layout);
        PrimitiveNode *span = t.add(nullptr, R"({"color":"#ff0000","fontWeight":700})", PrimitiveType::Text);
        owner(t, R"({"text":"ab cd","fontSize":10})", runsOf({{span->handle, -1, 3, 5}}));
        t.settle();

        DrawList list;
        list.build(t.root, nullResolver, &f.glyphs, 1.0f);
        CHECK(list.texts().size() == 5);
        CHECK(list.boxes().empty());
    }

    TEST_CASE("text spans: nested span opacity multiplies into glyphs and decorations") {
        LayoutTree t(1);
        SpanFixture f(t.layout);
        PrimitiveNode *outer = t.add(nullptr, R"({"opacity":0.5})", PrimitiveType::Text);
        PrimitiveNode *inner = t.add(nullptr, R"({"opacity":0.5,"color":"#ff0000","textDecorationLine":"underline"})",
                                     PrimitiveType::Text);
        owner(t, R"({"text":"ab cd","fontSize":10})", runsOf({{outer->handle, -1, 3, 5}, {inner->handle, 0, 3, 5}}));
        t.settle();

        DrawList list;
        list.build(t.root, nullResolver, &f.glyphs, 1.0f);
        REQUIRE(list.texts().size() == 5);
        CHECK(list.texts()[0].a == doctest::Approx(1.0f));
        CHECK(list.texts()[4].a == doctest::Approx(0.25f));
        CHECK(list.texts()[4].r == doctest::Approx(0.25f));
        REQUIRE(list.boxes().size() == 1);
        CHECK(list.boxes()[0].fillA == doctest::Approx(0.25f));
        CHECK(list.boxes()[0].x == doctest::Approx(12.5f));
    }

    TEST_CASE("text spans: a hidden span draws nothing but keeps its room") {
        LayoutTree t(1);
        SpanFixture f(t.layout);
        PrimitiveNode *hidden = t.add(nullptr,
                                      R"({"visibility":"hidden","backgroundColor":"#0000ff",)"
                                      R"("textDecorationLine":"underline"})",
                                      PrimitiveType::Text);
        owner(t, R"({"text":"ab cd ef","fontSize":10})", runsOf({{hidden->handle, -1, 3, 5}}));
        t.settle();

        DrawList list;
        list.build(t.root, nullResolver, &f.glyphs, 1.0f);
        REQUIRE(list.texts().size() == 6);
        CHECK(list.texts().back().x == doctest::Approx(30.0f));
        CHECK(list.boxes().empty());
    }

    TEST_CASE("text spans: a text shadow pass draws the underline at the shadow offset first") {
        LayoutTree t(1);
        SpanFixture f(t.layout);
        t.add(t.root,
              R"({"text":"ab","fontSize":10,"color":"#ffffff","textShadow":"2px 3px 0px #00ff00",)"
              R"("textDecorationLine":"underline"})",
              PrimitiveType::Text);
        t.settle();

        DrawList list;
        list.build(t.root, nullResolver, &f.glyphs, 1.0f);
        const auto green = boxesFilled(list, 0, 1, 0);
        const auto white = boxesFilled(list, 1, 1, 1);
        REQUIRE(green.size() == 1);
        REQUIRE(white.size() == 1);
        CHECK(green[0] < white[0]);
        CHECK(green[0]->x == doctest::Approx(white[0]->x + 2.0f));
        CHECK(green[0]->y == doctest::Approx(white[0]->y + 3.0f));
    }
}
