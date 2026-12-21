#include <doctest/doctest.h>

#include "layout/yoga/yoga_insets.h"

#include <yoga/Yoga.h>

#include <memory>

namespace creact::test {
    namespace {
        struct InsetBox {
            std::unique_ptr<YGNode, decltype(&YGNodeFree)> yoga{YGNodeNew(), &YGNodeFree};

            InsetBox() {
                YGNodeStyleSetWidth(yoga.get(), 100);
                YGNodeStyleSetHeight(yoga.get(), 80);
                YGNodeStyleSetPadding(yoga.get(), YGEdgeLeft, 1);
                YGNodeStyleSetPadding(yoga.get(), YGEdgeRight, 2);
                YGNodeStyleSetPadding(yoga.get(), YGEdgeTop, 3);
                YGNodeStyleSetPadding(yoga.get(), YGEdgeBottom, 4);
                YGNodeStyleSetBorder(yoga.get(), YGEdgeLeft, 10);
                YGNodeStyleSetBorder(yoga.get(), YGEdgeRight, 20);
                YGNodeStyleSetBorder(yoga.get(), YGEdgeTop, 30);
                YGNodeStyleSetBorder(yoga.get(), YGEdgeBottom, 40);
                YGNodeCalculateLayout(yoga.get(), YGUndefined, YGUndefined, YGDirectionLTR);
            }
        };
    }

    TEST_CASE("yoga insets: padding and border add up per edge") {
        const InsetBox box;
        CHECK(paddingBorderAt(box.yoga.get(), YGEdgeLeft) == doctest::Approx(11));
        CHECK(paddingBorderAt(box.yoga.get(), YGEdgeTop) == doctest::Approx(33));
        CHECK(paddingBorderAt(box.yoga.get(), YGEdgeBottom) == doctest::Approx(44));
    }

    TEST_CASE("yoga insets: axis insets sum both edges with or without padding") {
        const InsetBox box;
        CHECK(horizontalBorder(box.yoga.get()) == doctest::Approx(30));
        CHECK(verticalBorder(box.yoga.get()) == doctest::Approx(70));
        CHECK(horizontalPaddingBorder(box.yoga.get()) == doctest::Approx(33));
        CHECK(verticalPaddingBorder(box.yoga.get()) == doctest::Approx(77));
    }
}
