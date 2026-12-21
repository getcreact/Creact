#include "layout/image_measure.h"
#include "render/primitive_node.h"

#include <yoga/Yoga.h>
#include <doctest/doctest.h>

#include <cmath>

namespace creact::test {
    namespace {
        struct Box {
            float width;
            float height;
        };

        Box fit(const PrimitiveNode &node, Box natural, float width, YGMeasureMode widthMode, float height,
                YGMeasureMode heightMode) {
            const YGSize size = creact::fitIntrinsicSize(node, {natural.width, natural.height}, width, widthMode,
                                                         height, heightMode);

            return {size.width, size.height};
        }

        struct CappedNode {
            PrimitiveNode node;

            CappedNode(float maxWidth, float maxHeight) {
                node.yoga = YGNodeNew();
                if (!std::isnan(maxWidth)) YGNodeStyleSetMaxWidth(node.yoga, maxWidth);
                if (!std::isnan(maxHeight)) YGNodeStyleSetMaxHeight(node.yoga, maxHeight);
            }

            ~CappedNode() {
                YGNodeFree(node.yoga);
                node.yoga = nullptr;
            }

            CappedNode(const CappedNode &) = delete;

            CappedNode &operator=(const CappedNode &) = delete;
        };

        constexpr YGMeasureMode kExactly = YGMeasureModeExactly;
        constexpr YGMeasureMode kAtMost = YGMeasureModeAtMost;
        constexpr YGMeasureMode kUndefined = YGMeasureModeUndefined;
    }

    TEST_CASE("image fit: exact sides win, one exact side derives the other from the ratio") {
        PrimitiveNode free;
        const Box both = fit(free, {200, 50}, 30, kExactly, 40, kExactly);
        const Box byWidth = fit(free, {200, 50}, 100, kExactly, NAN, kUndefined);
        const Box byHeight = fit(free, {200, 50}, 500, kAtMost, 10, kExactly);

        CHECK(both.width == doctest::Approx(30));
        CHECK(both.height == doctest::Approx(40));
        CHECK(byWidth.width == doctest::Approx(100));
        CHECK(byWidth.height == doctest::Approx(25));
        CHECK(byHeight.width == doctest::Approx(40));
        CHECK(byHeight.height == doctest::Approx(10));
    }

    TEST_CASE("image fit: without a max size the natural size stays, also past an at-most limit") {
        PrimitiveNode free;
        const Box open = fit(free, {200, 50}, NAN, kUndefined, NAN, kUndefined);
        const Box squeezed = fit(free, {200, 50}, 100, kAtMost, 20, kAtMost);

        CHECK(open.width == doctest::Approx(200));
        CHECK(open.height == doctest::Approx(50));
        CHECK(squeezed.width == doctest::Approx(200));
        CHECK(squeezed.height == doctest::Approx(50));
    }

    TEST_CASE("image fit: a max size scales both sides down with the ratio") {
        const CappedNode byWidth(100, NAN);
        const Box width = fit(byWidth.node, {200, 50}, 100, kAtMost, 300, kAtMost);
        CHECK(width.width == doctest::Approx(100));
        CHECK(width.height == doctest::Approx(25));

        const CappedNode byBoth(100, 10);
        const Box both = fit(byBoth.node, {200, 50}, 100, kAtMost, 10, kAtMost);
        CHECK(both.width == doctest::Approx(40));
        CHECK(both.height == doctest::Approx(10));

        const CappedNode roomy(400, 400);
        const Box natural = fit(roomy.node, {200, 50}, 400, kAtMost, 400, kAtMost);
        CHECK(natural.width == doctest::Approx(200));
        CHECK(natural.height == doctest::Approx(50));
    }

    TEST_CASE("image fit: no natural size measures 0x0") {
        PrimitiveNode free;
        for (const Box natural: {Box{0, 50}, Box{200, 0}, Box{NAN, 50}, Box{200, NAN}}) {
            const Box size = fit(free, natural, 100, kExactly, NAN, kUndefined);
            CHECK(size.width == 0.0f);
            CHECK(size.height == 0.0f);
        }
    }
}
