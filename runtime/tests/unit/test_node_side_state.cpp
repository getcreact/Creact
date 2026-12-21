#include "layout_fixture.h"
#include "skipped_cases.h"

#include "layout/scroll_physics.h"
#include "layout/yoga/auto_min_size.h"
#include "render/primitive_node.h"

#include <doctest/doctest.h>

#include <cstddef>

namespace creact::test {
    namespace {
        constexpr size_t kPlainNodeBudget = 960;

#if defined(_ITERATOR_DEBUG_LEVEL) && _ITERATOR_DEBUG_LEVEL > 0
        constexpr bool kContainersCarryDebugBookkeeping = true;
#else
        constexpr bool kContainersCarryDebugBookkeeping = false;
#endif
    }

    TEST_CASE("node side state: a plain node stays inside its byte budget") {
        if (kContainersCarryDebugBookkeeping) CREACT_SKIP_CASE(Other, "debug iterators grow every container");

        CHECK(sizeof(PrimitiveNode) <= kPlainNodeBudget);
    }

    TEST_CASE("node side state: text layout caches exist only once text is measured") {
        LayoutTree t;
        auto *box = t.add(t.root, R"({"width":10,"height":10})");
        auto *text = t.add(t.root, R"({"text":"hello"})", PrimitiveType::Text);
        t.settle();

        CHECK_FALSE(box->hasTextCaches());
        CHECK_FALSE(t.root->hasTextCaches());
        CHECK(text->hasTextCaches());
        CHECK(text->footprintBytes() >= sizeof(PrimitiveNode) + sizeof(TextCaches));
    }

    TEST_CASE("node side state: text input state is created by input props only") {
        LayoutTree t;
        auto *box = t.add(t.root, R"({"placeholder":null,"caretPos":null,"focused":null})");
        auto *input = t.add(t.root, R"({"placeholder":"name","caretPos":2})", PrimitiveType::TextInput);

        CHECK_FALSE(box->hasInput());
        CHECK(box->input().caretVisible);
        REQUIRE(input->hasInput());
        CHECK(input->input().placeholder == "name");
        CHECK(input->input().caretPos == 2);
        CHECK(input->footprintBytes() == sizeof(PrimitiveNode) + sizeof(TextInputState));

        t.props(input, R"({"placeholder":null})");
        CHECK(input->input().placeholder.empty());
    }

    TEST_CASE("node side state: media state belongs to image props only") {
        LayoutTree t;
        auto *box = t.add(t.root, R"({"imageAsset":null,"markup":null})");
        auto *image = t.add(t.root, R"({"imageAsset":"logo.png","uv":[0,0,0.5,0.5]})", PrimitiveType::Image);
        t.settle();

        CHECK_FALSE(box->hasMedia());
        CHECK(box->media().uvW == doctest::Approx(1.0f));
        REQUIRE(image->hasMedia());
        CHECK(image->media().imageAsset == "logo.png");
        CHECK(image->media().uvW == doctest::Approx(0.5f));

        t.props(image, R"({"imageAsset":null})");
        CHECK(image->media().imageAsset.empty());
    }

    TEST_CASE("node side state: resetting a tint on a node without media creates no media state") {
        LayoutTree t;
        auto *box = t.add(t.root, R"({"imageTint":null,"tint":null})");
        t.settle();

        CHECK_FALSE(box->hasMedia());
    }

    TEST_CASE("node side state: insets are stored only for nodes that set them") {
        LayoutTree t;
        auto *plain = t.add(t.root, R"({"width":10,"top":null})");
        auto *sticky = t.add(t.root, R"({"position":"sticky","top":"10px"})");
        t.settle();

        CHECK_FALSE(plain->layoutSpec.hasInsets());
        CHECK_FALSE(static_cast<bool>(plain->layoutSpec.insets().expr(InsetSide::Top)));
        REQUIRE(sticky->layoutSpec.hasInsets());
        CHECK(static_cast<bool>(sticky->layoutSpec.insets().expr(InsetSide::Top)));
        CHECK(sticky->footprintBytes() == sizeof(PrimitiveNode) + sizeof(InsetSpec));

        t.props(sticky, R"({"position":"relative"})");
        CHECK_FALSE(static_cast<bool>(sticky->layoutSpec.insets().expr(InsetSide::Top)));
    }

    TEST_CASE("node side state: auto-min state is stored only for flex items the auto-min pass measures") {
        LayoutTree t;
        auto *roomy = t.add(t.root, R"({"display":"flex","width":400,"height":40})");
        auto *loose = t.add(roomy, R"({"width":50,"height":10})");
        auto *tight = t.add(t.root, R"({"display":"flex","width":100,"height":40})");
        auto *squeezed = t.add(tight, "{}");
        t.add(squeezed, R"({"width":300,"height":10})");
        t.settle();
        for (int pass = 0; pass < 4 && applyAutoMinSizes(t.root); ++pass) t.settle();

        CHECK_FALSE(loose->layoutSpec.hasAutoMin());
        CHECK(loose->footprintBytes() == sizeof(PrimitiveNode));
        REQUIRE(squeezed->layoutSpec.hasAutoMin());
        CHECK(squeezed->layoutSpec.autoMin().width == doctest::Approx(300));
        CHECK(squeezed->footprintBytes() == sizeof(PrimitiveNode) + sizeof(AutoMinState));
    }

    TEST_CASE("node side state: scroll motion is created for scrolled containers only") {
        LayoutTree t;
        auto *box = t.add(t.root, R"({"width":10,"height":10,"scrollY":5})");
        auto *scroller = t.add(t.root, R"({"width":100,"height":50,"overflow":"scroll"})");
        t.add(scroller, R"({"height":500})");
        t.settle();

        CHECK_FALSE(box->scroll.hasMotion());
        CHECK_FALSE(box->scroll.motion().held);
        CHECK(box->scroll.motion().friction == doctest::Approx(4.0f));

        noteScrolled(scroller);
        REQUIRE(scroller->scroll.hasMotion());
        CHECK(scroller->scroll.motion().idleSeconds == 0.0f);
        CHECK(scroller->scroll.sideBytes() == sizeof(ScrollMotion));
    }
}
