#include "render/paint_order.h"

#include <doctest/doctest.h>

#include <climits>
#include <cstdint>
#include <deque>
#include <vector>

namespace creact::test {
    namespace {
        struct Nodes {
            std::deque<PrimitiveNode> storage;

            PrimitiveNode *node(int zIndex = 0, PositionMode position = PositionMode::Static) {
                PrimitiveNode &n = storage.emplace_back();
                n.paint.zIndex = zIndex;
                n.layoutSpec.position = position;

                return &n;
            }

            PrimitiveNode *contents(std::vector<PrimitiveNode *> children) {
                PrimitiveNode *n = node();
                n->layoutSpec.display = DisplayMode::Contents;
                for (PrimitiveNode *c: children) {
                    c->parent = n;
                    n->children.push_back(c);
                }

                return n;
            }
        };

        std::vector<PrimitiveNode *> paintOrderOf(const std::vector<PrimitiveNode *> &children) {
            std::vector<PrimitiveNode *> out;
            sortedPaintOrder(children, out);

            return out;
        }
    }

    TEST_CASE("paint order: z-index sets the key and a positioned box at z-index 0 sits just above static boxes") {
        Nodes t;
        CHECK(paintOrderKey(t.node(-1)) == -2);
        CHECK(paintOrderKey(t.node(0)) == 0);
        CHECK(paintOrderKey(t.node(1)) == 2);

        CHECK(paintOrderKey(t.node(0, PositionMode::Static)) == 0);
        CHECK(paintOrderKey(t.node(0, PositionMode::Relative)) == 1);
        CHECK(paintOrderKey(t.node(0, PositionMode::Absolute)) == 1);
        CHECK(paintOrderKey(t.node(0, PositionMode::Sticky)) == 1);
        CHECK(paintOrderKey(t.node(0, PositionMode::Fixed)) == 1);

        CHECK(paintOrderKey(t.node(1, PositionMode::Absolute)) == 2);
        CHECK(paintOrderKey(t.node(1, PositionMode::Fixed)) == 2);
    }

    TEST_CASE("paint order: extreme z-index values keep their order and a missing node keys as 0") {
        Nodes t;
        CHECK(paintOrderKey(t.node(INT_MAX)) == int64_t(INT_MAX) * 2);
        CHECK(paintOrderKey(t.node(INT_MIN)) == int64_t(INT_MIN) * 2);
        CHECK(paintOrderKey(t.node(INT_MIN)) < paintOrderKey(t.node(-1)));
        CHECK(paintOrderKey(nullptr) == 0);
    }

    TEST_CASE("paint order: sorting keeps tree order among equal keys") {
        Nodes t;
        PrimitiveNode *a = t.node();
        PrimitiveNode *b = t.node();
        PrimitiveNode *c = t.node();

        CHECK(paintOrderOf({a, b, c}) == std::vector<PrimitiveNode *>{a, b, c});
    }

    TEST_CASE("paint order: negative z-index paints first, then static, positioned and positive z-index") {
        Nodes t;
        PrimitiveNode *raised = t.node(1);
        PrimitiveNode *badge = t.node(0, PositionMode::Absolute);
        PrimitiveNode *content = t.node();
        PrimitiveNode *below = t.node(-1);
        PrimitiveNode *more = t.node();

        CHECK(paintOrderOf({raised, badge, content, below, more}) ==
              std::vector<PrimitiveNode *>{below, content, more, badge, raised});
    }

    TEST_CASE("paint order: only display contents with children outside the top layer is boxless") {
        Nodes t;
        PrimitiveNode *withChildren = t.contents({t.node()});
        PrimitiveNode *empty = t.contents({});
        PrimitiveNode *promoted = t.contents({t.node()});
        promoted->topLayer = 1;

        CHECK(boxless(withChildren));
        CHECK_FALSE(boxless(empty));
        CHECK_FALSE(boxless(promoted));
        CHECK_FALSE(boxless(t.node()));
        CHECK_FALSE(boxless(nullptr));
    }

    TEST_CASE("paint order: flattening two nested display contents levels keeps document order") {
        Nodes t;
        PrimitiveNode *first = t.node();
        PrimitiveNode *inner1 = t.node();
        PrimitiveNode *inner2 = t.node();
        PrimitiveNode *middle = t.node();
        PrimitiveNode *last = t.node();
        PrimitiveNode *outer = t.contents({t.contents({inner1, inner2}), middle});

        std::vector<PrimitiveNode *> out;
        appendFlattened({first, outer, last}, out);

        CHECK(out == std::vector<PrimitiveNode *>{first, inner1, inner2, middle, last});
    }

    TEST_CASE("paint order: empty lists and null entries count as boxed and in order") {
        Nodes t;
        CHECK_FALSE(anyBoxless({}));
        CHECK(inPaintOrder({}));

        CHECK_FALSE(anyBoxless({nullptr, t.node()}));
        CHECK(inPaintOrder({nullptr, t.node()}));
        CHECK(anyBoxless({nullptr, t.contents({t.node()})}));
    }

    TEST_CASE("paint order: children are in paint order only when sorting would move none of them") {
        Nodes t;
        PrimitiveNode *content = t.node();
        PrimitiveNode *overlay = t.node(0, PositionMode::Absolute);
        PrimitiveNode *raised = t.node(2);

        CHECK(inPaintOrder({content, overlay, raised}));
        CHECK_FALSE(inPaintOrder({overlay, content}));
        CHECK_FALSE(inPaintOrder({raised, content}));
        CHECK_FALSE(inPaintOrder({content, t.node(-1)}));
    }

    TEST_CASE("paint order: one child order pass reports both flattening and sorting") {
        Nodes t;
        const std::vector<PrimitiveNode *> sorted = {
            t.node(-1), t.node(), t.node(0, PositionMode::Relative), t.node(2)
        };
        CHECK_FALSE(childOrderOf(sorted).flatten);
        CHECK(childOrderOf(sorted).sorted);

        const std::vector<PrimitiveNode *> unsorted = {t.node(3), t.node(1)};
        CHECK_FALSE(childOrderOf(unsorted).sorted);

        const std::vector<PrimitiveNode *> nested = {t.node(), t.contents({t.node()})};
        CHECK(childOrderOf(nested).flatten);
        CHECK(childOrderOf(nested).sorted);

        const ChildOrder empty = childOrderOf({});
        CHECK_FALSE(empty.flatten);
        CHECK(empty.sorted);
    }
}
