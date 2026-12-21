#include "paint_key_fixture.h"

#include "render/primitive_node.h"

#include <doctest/doctest.h>

#include <cstdint>

namespace creact::test {
    namespace {
        int weightUnder(int parentWeight, int8_t direction) {
            PaintKeyFixture f;
            auto *parent = f.with(R"({})");
            parent->paint.fontWeight = parentWeight;
            auto *child = f.with(R"({"fontWeight":400})");
            child->paint.text.fontWeightRelative = direction;
            f.layout.appendChild(parent, child);
            f.layout.resolveInheritance(parent);

            return child->paint.fontWeight;
        }
    }

    TEST_CASE("font weight inheritance: bolder and lighter follow the CSS Fonts relative weight table") {
        CHECK(weightUnder(99, 1) == 400);
        CHECK(weightUnder(349, 1) == 400);
        CHECK(weightUnder(350, 1) == 700);
        CHECK(weightUnder(549, 1) == 700);
        CHECK(weightUnder(550, 1) == 900);
        CHECK(weightUnder(899, 1) == 900);
        CHECK(weightUnder(900, 1) == 900);
        CHECK(weightUnder(950, 1) == 950);

        CHECK(weightUnder(99, -1) == 99);
        CHECK(weightUnder(100, -1) == 100);
        CHECK(weightUnder(549, -1) == 100);
        CHECK(weightUnder(550, -1) == 400);
        CHECK(weightUnder(749, -1) == 400);
        CHECK(weightUnder(750, -1) == 700);
        CHECK(weightUnder(900, -1) == 700);
    }

    TEST_CASE("font weight inheritance: a bolder weight passes on its resolved value and an explicit child weight wins") {
        PaintKeyFixture f;
        auto *parent = f.with(R"({"fontWeight":300})");
        auto *bolder = f.with(R"({"fontWeight":400})");
        bolder->paint.text.fontWeightRelative = 1;
        auto *inheriting = f.with(R"({})");
        auto *numeric = f.with(R"({"fontWeight":800})");
        f.layout.appendChild(parent, bolder);
        f.layout.appendChild(bolder, inheriting);
        f.layout.appendChild(bolder, numeric);

        f.layout.resolveInheritance(parent);
        CHECK(bolder->paint.fontWeight == 400);
        CHECK(inheriting->paint.fontWeight == 400);
        CHECK(numeric->paint.fontWeight == 800);
    }

    TEST_CASE("font weight inheritance: the bolder and lighter keywords resolve against the parent weight") {
        PaintKeyFixture f;
        PrimitiveNode *regular = f.add(f.root, R"({"fontWeight":400})");
        PrimitiveNode *bolder = f.add(regular, R"({"fontWeight":"bolder"})", PrimitiveType::Text);
        PrimitiveNode *bold = f.add(f.root, R"({"fontWeight":700})");
        PrimitiveNode *lighter = f.add(bold, R"({"fontWeight":"Lighter"})", PrimitiveType::Text);
        f.settle();
        CHECK(bolder->paint.fontWeight == 700);
        CHECK(lighter->paint.fontWeight == 400);

        f.props(bolder, R"({"fontWeight":300})");
        CHECK(bolder->paint.text.fontWeightRelative == 0);
        f.settle();
        CHECK(bolder->paint.fontWeight == 300);
    }
}
