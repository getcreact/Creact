#include <doctest/doctest.h>

#include "compositing_fixtures.h"

#include "render/backend/draw/draw_buffers.h"

namespace creact::test {
    namespace {
        void addBox(DrawBuffers &buffers) {
            BoxInstance box{};
            buffers.addBox(box);
        }
    }

    TEST_CASE("draw layers: endLayer stores the bounds and adds a premultiplied composite") {
        DrawBuffers buffers;
        const size_t begin = buffers.beginLayer();
        buffers.setLayerSpace(LayerSpace{1.0f, 1.0f, 100, 200});
        buffers.endLayer(begin, ClipRect{10, 20, 30, 40}, fullLayerRect(buffers.layerSpace()), 0.5f, false, 3);

        const DrawCmd &opened = buffers.commands()[begin];
        CHECK(opened.kind == DrawKind::BeginLayer);
        CHECK(opened.clip.x == 10);
        CHECK(opened.clip.w == 30);

        const DrawCmd &closed = buffers.commands().back();
        CHECK(closed.kind == DrawKind::EndLayer);
        CHECK(closed.instanceCount == 1);
        CHECK(closed.effect == 3);

        REQUIRE(buffers.images().size() == 1);
        const ImageInstance &composite = buffers.images()[closed.instanceFirst];
        CHECK(composite.x == 10);
        CHECK(composite.h == 40);
        CHECK(composite.uvX == doctest::Approx(0.1f));
        CHECK(composite.uvW == doctest::Approx(0.3f));
        CHECK(composite.uvY == doctest::Approx(0.1f));
        CHECK(composite.uvH == doctest::Approx(0.2f));
        CHECK(composite.a == doctest::Approx(0.5f));
        CHECK(composite.r == doctest::Approx(0.5f));
        CHECK(composite.premultiplied == 1.0f);
    }

    TEST_CASE("draw layers: endLayer flips the uv rows for a bottom-up target") {
        DrawBuffers buffers;
        buffers.setLayerSpace(LayerSpace{1.0f, 1.0f, 100, 200});
        buffers.endLayer(buffers.beginLayer(), ClipRect{10, 20, 30, 40}, fullLayerRect(buffers.layerSpace()), 1.0f,
                         true);

        const ImageInstance &composite = buffers.images().back();
        CHECK(composite.uvY == doctest::Approx(0.9f));
        CHECK(composite.uvH == doctest::Approx(-0.2f));
        CHECK(buffers.commands().back().effect == -1);
    }

    TEST_CASE("draw layers: a zero viewport does not divide by zero") {
        DrawBuffers buffers;
        buffers.setLayerSpace(LayerSpace{1.0f, 1.0f, 0, 0});
        buffers.endLayer(buffers.beginLayer(), ClipRect{10, 20, 30, 40}, fullLayerRect(buffers.layerSpace()), 1.0f,
                         false);

        const ImageInstance &composite = buffers.images().back();
        CHECK(composite.uvX == doctest::Approx(10.0f));
        CHECK(composite.uvH == doctest::Approx(40.0f));
    }

    TEST_CASE("draw layers: dropLayer removes only a BeginLayer command") {
        DrawBuffers buffers;
        addBox(buffers);
        const size_t begin = buffers.beginLayer();
        addBox(buffers);

        buffers.dropLayer(0);
        buffers.dropLayer(99);
        CHECK(buffers.commands().size() == 3);

        buffers.dropLayer(begin);
        CHECK(countKind(buffers.commands(), DrawKind::BeginLayer) == 0);
    }

    TEST_CASE("draw layers: dropLayer merges the flattened draw back into the batch before it") {
        DrawBuffers buffers;
        addBox(buffers);
        const size_t begin = buffers.beginLayer();
        addBox(buffers);

        buffers.dropLayer(begin);
        REQUIRE(buffers.commands().size() == 1);
        CHECK(buffers.commands()[0].instanceFirst == 0);
        CHECK(buffers.commands()[0].instanceCount == 2);

        addBox(buffers);
        REQUIRE(buffers.commands().size() == 1);
        CHECK(buffers.commands()[0].instanceCount == 3);
    }

    TEST_CASE("draw layers: dropLayer keeps draws of another kind or with a gradient apart") {
        DrawBuffers buffers;
        addBox(buffers);
        const size_t imageLayer = buffers.beginLayer();
        buffers.addImage(ImageInstance{}, DrawKind::Image, nullptr, 0.0f);
        buffers.dropLayer(imageLayer);
        CHECK(buffers.commands().size() == 2);

        const size_t gradientLayer = buffers.beginLayer();
        buffers.addGradientBox(BoxInstance{}, GradientUniforms{});
        buffers.dropLayer(gradientLayer);
        CHECK(buffers.commands().size() == 3);
        CHECK(countKind(buffers.commands(), DrawKind::BeginLayer) == 0);
    }

    TEST_CASE("draw layers: suspendClips closes the clips above a depth and resumeClips reopens them in order") {
        DrawBuffers buffers;
        buffers.beginClip(ClipRect{0, 0, 100, 100});
        buffers.beginClip(ClipRect{10, 10, 50, 50});
        buffers.beginClip(ClipRect{20, 20, 10, 10});

        const DrawBuffers::SuspendedClips suspended = buffers.suspendClips(1);
        CHECK(buffers.clipDepth() == 1);
        CHECK(countKind(buffers.commands(), DrawKind::EndClip) == 2);
        REQUIRE(suspended.cmds.size() == 2);

        const size_t before = buffers.commands().size();
        buffers.resumeClips(suspended);
        CHECK(buffers.clipDepth() == 3);
        REQUIRE(buffers.commands().size() == before + 2);
        CHECK(buffers.commands()[before].clip.x == 10);
        CHECK(buffers.commands()[before + 1].clip.x == 20);
        REQUIRE(buffers.clipBounds() != nullptr);
        CHECK(buffers.clipBounds()->x == 20);
        CHECK(buffers.clipBounds()->w == 10);
    }

    TEST_CASE("draw layers: suspendClips at or above the clip depth does nothing") {
        DrawBuffers buffers;
        buffers.beginClip(ClipRect{0, 0, 100, 100});
        const size_t before = buffers.commands().size();

        CHECK(buffers.suspendClips(1).cmds.empty());
        CHECK(buffers.suspendClips(5).bounds.empty());
        CHECK(buffers.commands().size() == before);
        CHECK(buffers.clipDepth() == 1);
    }
}
