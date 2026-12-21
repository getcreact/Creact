#include <doctest/doctest.h>

#include "diagnostics/log.h"
#include "render/backend/clip_shape_stack.h"

#include <cstddef>
#include <vector>

namespace creact::test {
    namespace {
        std::vector<ClipShape> shapesWithHalfWidths(int count) {
            auto shapes = std::vector<ClipShape>(size_t(count));
            for (int i = 0; i < count; ++i) shapes[size_t(i)].halfW = float(i + 1);

            return shapes;
        }

        float shapeCount(const ClipShapeStack &stack) {
            return stack.uniforms().info[0];
        }

        float innermostHalfWidth(const ClipShapeStack &stack) {
            return stack.uniforms().offset[0][2];
        }
    }

    TEST_CASE("clip shape stack: a shape fills the uniforms and popping it clears them") {
        std::vector<ClipShape> shapes(1);
        shapes[0].toLocal[4] = 5.0f;
        shapes[0].halfW = 10.0f;
        shapes[0].halfH = 20.0f;
        shapes[0].radii[2] = 3.0f;
        ClipShapeStack stack(shapes);
        CHECK_FALSE(stack.active());
        CHECK_FALSE(stack.takeChanged());

        stack.push(0);
        CHECK(stack.active());
        CHECK(stack.takeChanged());
        CHECK_FALSE(stack.takeChanged());
        CHECK(stack.uniforms().offset[0][0] == 5.0f);
        CHECK(stack.uniforms().offset[0][3] == 20.0f);
        CHECK(stack.uniforms().radii[0][2] == 3.0f);
        CHECK(stack.uniforms().matrix[0][0] == 1.0f);

        stack.pop();
        CHECK_FALSE(stack.active());
        CHECK(stack.takeChanged());
    }

    TEST_CASE("clip shape stack: plain clips and unchanged shapes do not flag a change") {
        const std::vector<ClipShape> shapes = shapesWithHalfWidths(1);
        ClipShapeStack stack(shapes);
        stack.push(0);
        CHECK(stack.takeChanged());

        stack.push(-1);
        stack.pop();
        CHECK_FALSE(stack.takeChanged());

        stack.push(0);
        CHECK(stack.takeChanged());
        stack.pop();
        CHECK(stack.takeChanged());
        CHECK(shapeCount(stack) == 1.0f);
    }

    TEST_CASE("clip shape stack: only the innermost shapes reach the uniforms, with a warning") {
        creact::diag::resetWarnOnce("clip-shapes");
        const std::vector<ClipShape> shapes = shapesWithHalfWidths(3);
        ClipShapeStack stack(shapes);
        stack.push(0);
        stack.push(1);
        CHECK(creact::diag::warnOnceCount("clip-shapes") == 0);

        stack.push(2);
        CHECK(shapeCount(stack) == 2.0f);
        CHECK(innermostHalfWidth(stack) == 3.0f);
        CHECK(stack.uniforms().offset[1][2] == 2.0f);
        CHECK(creact::diag::warnOnceCount("clip-shapes") == 1);

        stack.pop();
        CHECK(innermostHalfWidth(stack) == 2.0f);
        CHECK(stack.uniforms().offset[1][2] == 1.0f);
        creact::diag::resetWarnOnce("clip-shapes");
    }

    TEST_CASE("clip shape stack: indices outside the shape list are skipped and popping an empty stack is harmless") {
        const std::vector<ClipShape> shapes = shapesWithHalfWidths(1);
        ClipShapeStack stack(shapes);
        stack.pop();
        CHECK_FALSE(stack.takeChanged());

        stack.push(0);
        stack.push(7);
        CHECK(shapeCount(stack) == 1.0f);
        CHECK(innermostHalfWidth(stack) == 1.0f);

        stack.pop();
        stack.pop();
        CHECK_FALSE(stack.active());
    }

    TEST_CASE("clip shape stack: reset drops every open shape and the pending change") {
        const std::vector<ClipShape> shapes = shapesWithHalfWidths(2);
        ClipShapeStack stack(shapes);
        stack.push(0);
        stack.push(1);
        stack.reset();
        CHECK(shapeCount(stack) == 0.0f);
        CHECK_FALSE(stack.takeChanged());
        CHECK_FALSE(stack.active());
        stack.push(1);
        CHECK(shapeCount(stack) == 1.0f);
        CHECK(stack.takeChanged());
    }
}
