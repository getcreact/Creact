#ifndef CREACT_TESTS_UNIT_NESTED_BOXES_FIXTURE_H
#define CREACT_TESTS_UNIT_NESTED_BOXES_FIXTURE_H

#include "router_harness.h"

namespace creact::test {
    struct NestedBoxes {
        RouterHarness h;
        creact::PrimitiveNode *outer = nullptr;
        creact::PrimitiveNode *inner = nullptr;

        NestedBoxes() {
            outer = h.tree.add(h.tree.root, R"({"width":200,"height":200})");
            inner = h.tree.add(outer, R"({"width":50,"height":50})");
            h.tree.settle();
        }
    };
}

#endif
