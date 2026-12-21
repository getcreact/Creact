#include <doctest/doctest.h>

#include "render/backend/scissor_stack.h"

#include <limits>

namespace creact::test {
    TEST_CASE("scissor stack: an empty stack covers the framebuffer") {
        ScissorStack stack(640, 480, ScissorScale{2.0f, 2.0f});

        CHECK(stack.top() == ScissorRect{0, 0, 640, 480});
    }

    TEST_CASE("scissor stack: a clip scales into framebuffer pixels") {
        CHECK(scissorForClip(ClipRect{10, 20, 30, 40}, ScissorScale{2.0f, 2.0f}, 640, 480) ==
              ScissorRect{20, 40, 60, 80});
    }

    TEST_CASE("scissor stack: a clip hanging off the top-left keeps only its visible part") {
        CHECK(scissorForClip(ClipRect{-50, -20, 100, 60}, ScissorScale{1.0f, 1.0f}, 640, 480) ==
              ScissorRect{0, 0, 50, 40});
    }

    TEST_CASE("scissor stack: the vertical axis uses the vertical scale") {
        CHECK(scissorForClip(ClipRect{10, 10, 10, 10}, ScissorScale{1.0f, 2.0f}, 640, 480) ==
              ScissorRect{10, 20, 10, 20});
    }

    TEST_CASE("scissor stack: a clip with a NaN edge clips everything") {
        const float nan = std::numeric_limits<float>::quiet_NaN();

        CHECK(scissorForClip(ClipRect{nan, 0, 10, 10}, ScissorScale{}, 640, 480).w == 0);
        CHECK(scissorForClip(ClipRect{0, 0, 10, nan}, ScissorScale{}, 640, 480).h == 0);
    }

    TEST_CASE("scissor stack: nested clips intersect and pop back to the parent") {
        ScissorStack stack(640, 480, ScissorScale{});
        stack.push(ClipRect{0, 0, 100, 100});
        stack.push(ClipRect{50, 50, 100, 100});

        CHECK(stack.top() == ScissorRect{50, 50, 50, 50});

        stack.pop();
        CHECK(stack.top() == ScissorRect{0, 0, 100, 100});
    }

    TEST_CASE("scissor stack: a clip far past the int range still covers the framebuffer") {
        CHECK(scissorForClip(ClipRect{0, 0, 1e20f, 1e20f}, ScissorScale{1.0f, 1.0f}, 640, 480) ==
              ScissorRect{0, 0, 640, 480});
        CHECK(scissorForClip(ClipRect{-1e20f, -1e20f, 3e20f, 3e20f}, ScissorScale{1.0f, 1.0f}, 640, 480) ==
              ScissorRect{0, 0, 640, 480});
    }

    TEST_CASE("scissor stack: a layer bound narrows every clip until it is popped") {
        ScissorStack stack(640, 480, ScissorScale{});
        stack.pushBound(ScissorRect{20, 20, 40, 40});

        CHECK_FALSE(stack.empty());
        CHECK(stack.top() == ScissorRect{20, 20, 40, 40});

        stack.push(ClipRect{0, 0, 30, 30});
        CHECK(stack.top() == ScissorRect{20, 20, 10, 10});

        stack.popBound();
        CHECK(stack.top() == ScissorRect{0, 0, 30, 30});
    }

    TEST_CASE("scissor stack: popping a clip opened before the layer keeps the layer bound") {
        ScissorStack stack(640, 480, ScissorScale{});
        stack.push(ClipRect{0, 0, 100, 100});
        stack.pushBound(ScissorRect{10, 10, 20, 20});
        stack.pop();

        CHECK(stack.top() == ScissorRect{10, 10, 20, 20});
    }

    TEST_CASE("scissor stack: nested layer bounds intersect") {
        ScissorStack stack(640, 480, ScissorScale{});
        stack.pushBound(ScissorRect{0, 0, 50, 50});
        stack.pushBound(ScissorRect{40, 40, 50, 50});

        CHECK(stack.top() == ScissorRect{40, 40, 10, 10});

        stack.popBound();
        CHECK(stack.top() == ScissorRect{0, 0, 50, 50});
    }

    TEST_CASE("scissor stack: reset empties the stack and takes the next frame's size and scale") {
        ScissorStack stack(100, 50, ScissorScale{1.0f, 1.0f});
        stack.push(ClipRect{10, 10, 20, 20});
        stack.pushBound(ScissorRect{0, 0, 30, 30});
        stack.reset(200, 80, ScissorScale{2.0f, 2.0f});

        CHECK(stack.empty());
        CHECK(stack.top() == ScissorRect{0, 0, 200, 80});

        stack.push(ClipRect{10, 10, 20, 20});
        CHECK(stack.top() == ScissorRect{20, 20, 40, 40});
    }

    TEST_CASE("scissor stack: a rect contains itself and its inner rects but not one crossing its edge") {
        const ScissorRect outer{10, 10, 100, 50};

        CHECK(contains(outer, outer));
        CHECK(contains(outer, ScissorRect{20, 20, 10, 10}));
        CHECK_FALSE(contains(outer, ScissorRect{100, 20, 20, 10}));
        CHECK_FALSE(contains(outer, ScissorRect{5, 20, 10, 10}));
    }
}
