#include <doctest/doctest.h>

#include "layout/fixed_position.h"
#include "layout/sticky.h"
#include "layout/yoga/length_expr.h"
#include "layout/yoga/length_parse.h"
#include "render/primitive_node.h"

#include <yoga/Yoga.h>

#include <deque>
#include <memory>
#include <optional>
#include <string_view>

namespace creact::test {
    namespace {
        struct StickyTree {
            std::deque<PrimitiveNode> nodes;
            PrimitiveNode *root = box(nullptr, 0, 100, 100);
            PrimitiveNode *scroller = box(root, 0, 100, 100);
            PrimitiveNode *section = box(scroller, 0, 100, 300);

            StickyTree() { scroller->overflow = OverflowMode::Scroll; }

            PrimitiveNode *box(PrimitiveNode *parent, float y, float w, float h) {
                PrimitiveNode &n = nodes.emplace_back();
                n.layout.y = y;
                n.layout.w = w;
                n.layout.h = h;
                n.parent = parent;
                if (parent) parent->children.push_back(&n);

                return &n;
            }

            PrimitiveNode *sticky(PrimitiveNode *parent, float y, float h) {
                PrimitiveNode *n = box(parent, y, 100, h);
                n->layoutSpec.position = PositionMode::Sticky;

                return n;
            }
        };

        void setInset(PrimitiveNode *n, InsetSide side, std::string_view value) {
            std::optional<LengthExpr> e = parseLengthExpr(value);
            REQUIRE(e);
            n->layoutSpec.editInsets().expr(side) = std::make_shared<const LengthExpr>(std::move(*e));
        }
    }

    TEST_CASE("sticky: top sticks inside the scrollport and stops at the end of its containing block") {
        StickyTree t;
        PrimitiveNode *header = t.sticky(t.section, 0, 20);
        setInset(header, InsetSide::Top, "0px");

        CHECK(stickyOffsetOf(header).dy == doctest::Approx(0));

        t.scroller->layout.scrollY = 50;
        CHECK(stickyOffsetOf(header).dy == doctest::Approx(50));
        CHECK(stickyOffsetOf(header).dx == doctest::Approx(0));

        t.scroller->layout.scrollY = 290;
        CHECK(stickyOffsetOf(header).dy == doctest::Approx(280));
    }

    TEST_CASE("sticky: bottom pulls a box below the scrollport up to its bottom edge") {
        StickyTree t;
        PrimitiveNode *footer = t.sticky(t.section, 200, 20);
        setInset(footer, InsetSide::Bottom, "10px");

        CHECK(stickyOffsetOf(footer).dy == doctest::Approx(-130));
    }

    TEST_CASE("sticky: with top and bottom set on a box taller than the scrollport, top wins") {
        StickyTree t;
        PrimitiveNode *tall = t.sticky(t.section, 0, 150);
        setInset(tall, InsetSide::Top, "0px");
        setInset(tall, InsetSide::Bottom, "0px");

        t.scroller->layout.scrollY = 20;
        CHECK(stickyOffsetOf(tall).dy == doctest::Approx(20));
    }

    TEST_CASE("sticky: the bottom margin keeps the box that far from the end of its containing block") {
        StickyTree t;
        PrimitiveNode *header = t.sticky(t.section, 0, 20);
        setInset(header, InsetSide::Top, "0px");
        const std::unique_ptr<YGNode, decltype(&YGNodeFree)> yoga{YGNodeNew(), &YGNodeFree};
        header->yoga = yoga.get();
        YGNodeStyleSetMargin(header->yoga, YGEdgeBottom, 10);
        YGNodeCalculateLayout(header->yoga, 100, 20, YGDirectionLTR);

        t.scroller->layout.scrollY = 290;
        CHECK(stickyOffsetOf(header).dy == doctest::Approx(270));
    }

    TEST_CASE("sticky: a display: contents parent is skipped when finding the containing block") {
        StickyTree t;
        PrimitiveNode *wrapper = t.box(t.section, 0, 0, 0);
        wrapper->layoutSpec.display = DisplayMode::Contents;
        PrimitiveNode *header = t.sticky(wrapper, 0, 20);
        setInset(header, InsetSide::Top, "0px");

        t.scroller->layout.scrollY = 50;
        CHECK(stickyOffsetOf(header).dy == doctest::Approx(50));
    }

    TEST_CASE("sticky: accumulated offsets add sticky ancestors, but not across a fixed descendant") {
        StickyTree t;
        PrimitiveNode *header = t.sticky(t.section, 0, 20);
        setInset(header, InsetSide::Top, "0px");
        PrimitiveNode *label = t.box(header, 0, 100, 10);
        PrimitiveNode *overlay = t.box(header, 0, 100, 10);
        overlay->layoutSpec.position = PositionMode::Fixed;

        t.scroller->layout.scrollY = 50;
        CHECK(accumulatedStickyOffset(label).dy == doctest::Approx(50));
        CHECK(accumulatedStickyOffset(overlay).dy == doctest::Approx(0));
        CHECK(fixedContainingBlock(overlay) == t.root);
    }

    TEST_CASE("sticky: a sticky box inside a stuck sticky box moves only by what it adds") {
        StickyTree t;
        PrimitiveNode *sidebar = t.sticky(t.section, 0, 200);
        setInset(sidebar, InsetSide::Top, "0px");
        PrimitiveNode *header = t.sticky(sidebar, 0, 20);
        setInset(header, InsetSide::Top, "0px");

        t.scroller->layout.scrollY = 50;
        CHECK(stickyOffsetOf(header).dy == doctest::Approx(0));
        CHECK(accumulatedStickyOffset(header).dy == doctest::Approx(50));

        t.scroller->layout.scrollY = 150;
        CHECK(stickyOffsetOf(sidebar).dy == doctest::Approx(100));
        CHECK(accumulatedStickyOffset(header).dy == doctest::Approx(150));
    }

    TEST_CASE("sticky: non-sticky nodes and nodes without a parent have no offset") {
        StickyTree t;
        CHECK(stickyOffsetOf(t.section).dy == doctest::Approx(0));
        CHECK(stickyOffsetOf(nullptr).dx == doctest::Approx(0));

        t.root->layoutSpec.position = PositionMode::Sticky;
        setInset(t.root, InsetSide::Top, "0px");
        CHECK(stickyOffsetOf(t.root).dy == doctest::Approx(0));
    }
}
