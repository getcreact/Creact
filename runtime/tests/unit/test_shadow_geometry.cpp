#include <doctest/doctest.h>

#include "render/backend/shadow_geometry.h"

namespace creact::test {
    TEST_CASE("blur blit scissor: a box far past the int range is clamped to the viewport") {
        const creact::ScissorRect clip{0, 0, 640, 480};
        const creact::Size2 size{640.0f, 480.0f};

        CHECK(creact::blitScissor(creact::BlurBox{0.0f, 0.0f, 1e20f, 1e20f}, size, size, clip) == clip);
    }
}
