#include <doctest/doctest.h>

#include "render/backend/layer_stack.h"

namespace creact::test {
    namespace {
        constexpr int kBase = 100;
    }

    TEST_CASE("layer stack: the base target is current while no layer is open") {
        LayerStack<int> layers(kBase);

        CHECK(layers.current() == kBase);
        CHECK(layers.depth() == 0);
        CHECK_FALSE(layers.pop().has_value());
    }

    TEST_CASE("layer stack: a layer without a target is counted but skipped") {
        LayerStack<int> layers(kBase);
        layers.push(1, ClipRect{});
        layers.push(0, ClipRect{});

        CHECK(layers.depth() == 2);
        CHECK(layers.current() == 1);
        CHECK(layers.below(1) == kBase);
    }

    TEST_CASE("layer stack: below skips open targets from the top") {
        LayerStack<int> layers(kBase);
        layers.push(1, ClipRect{});
        layers.push(2, ClipRect{});

        CHECK(layers.current() == 2);
        CHECK(layers.below(1) == 1);
        CHECK(layers.below(2) == kBase);
    }

    TEST_CASE("layer stack: pop returns the top layer with its bounds") {
        LayerStack<int> layers(kBase);
        layers.push(1, ClipRect{1, 2, 3, 4});
        layers.push(2, ClipRect{5, 6, 7, 8});

        const auto top = layers.pop();
        REQUIRE(top.has_value());
        CHECK(top->target == 2);
        CHECK(top->bounds.x == 5);
        CHECK(top->bounds.h == 8);
        CHECK(layers.current() == 1);
    }

    TEST_CASE("layer stack: reset closes every layer and swaps the base target") {
        LayerStack<int> layers(kBase);
        layers.push(1, ClipRect{});
        layers.push(2, ClipRect{});
        layers.reset(7);
        CHECK(layers.depth() == 0);
        CHECK(layers.current() == 7);
    }
}
