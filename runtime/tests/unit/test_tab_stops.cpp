#include "focus_traversal_fixture.h"

#include <doctest/doctest.h>

namespace creact::test {
    TEST_CASE("tab stops: controls hidden with visibility are skipped, also through a hidden ancestor") {
        TabForm f;
        PrimitiveNode *a = f.field();
        f.box(nullptr, R"({"width":80,"height":20,"role":"button","visibility":"hidden"})");
        PrimitiveNode *hiddenGroup = f.box(nullptr, R"({"width":300,"height":20,"visibility":"hidden"})");
        f.field(hiddenGroup);
        PrimitiveNode *b = f.field();
        f.h.tree.settle();

        f.tab();
        CHECK(f.focusedHandle() == a->handle);
        f.tab();
        CHECK(f.focusedHandle() == b->handle);
    }

    TEST_CASE("tab stops: display:none, zero-size, clipped-out, disabled and tabIndex -1 nodes are skipped") {
        TabForm f;
        PrimitiveNode *first = f.field();
        f.field(nullptr, R"(,"display":"none")");
        PrimitiveNode *hiddenParent = f.box(nullptr, R"({"width":100,"height":20,"display":"none"})");
        f.field(hiddenParent);
        f.h.tree.add(f.h.tree.root, R"({"width":0,"height":20})", PrimitiveType::TextInput);
        PrimitiveNode *clip = f.box(nullptr, R"({"width":100,"height":20,"overflow":"hidden"})");
        f.field(clip, R"(,"position":"absolute","top":200)");
        f.field(nullptr, R"(,"disabled":true)");
        f.box(nullptr, R"({"width":80,"height":20,"role":"button","disabled":true})");
        f.field(nullptr, R"(,"tabIndex":-1)");
        PrimitiveNode *last = f.field();
        f.h.tree.settle();

        f.h.router->setFocus(first);
        f.tab();
        CHECK(f.focusedHandle() == last->handle);
        f.tab();
        CHECK(f.focusedHandle() == first->handle);
    }

    TEST_CASE("tab stops: a node scrolled out of its scroll container is still reachable") {
        TabForm f;
        PrimitiveNode *first = f.field();
        PrimitiveNode *scroller = f.box(nullptr, R"({"width":100,"height":40,"overflow":"scroll"})");
        f.box(scroller, R"({"width":100,"height":200,"flexShrink":0})");
        PrimitiveNode *below = f.field(scroller, R"(,"flexShrink":0)");
        f.h.tree.settle();

        f.h.router->setFocus(first);
        f.tab();
        CHECK(f.focusedHandle() == below->handle);
    }

    TEST_CASE("tab stops: a field partly clipped by overflow:hidden is still a tab stop") {
        TabForm f;
        PrimitiveNode *first = f.field();
        PrimitiveNode *clip = f.box(nullptr, R"({"width":100,"height":20,"overflow":"hidden"})");
        PrimitiveNode *partlyVisible = f.field(clip, R"(,"position":"absolute","top":10)");
        f.h.tree.settle();

        f.h.router->setFocus(first);
        f.tab();
        CHECK(f.focusedHandle() == partlyVisible->handle);
    }

    TEST_CASE("tab stops: a box with an href is a tab stop, a box with an empty href is not") {
        TabForm f;
        PrimitiveNode *link = f.box(nullptr, R"({"width":80,"height":20,"href":"/about"})");
        f.box(nullptr, R"({"width":80,"height":20,"href":""})");
        PrimitiveNode *input = f.field();
        f.h.tree.settle();

        f.tab();
        CHECK(f.focusedHandle() == link->handle);
        f.tab();
        CHECK(f.focusedHandle() == input->handle);
        f.tab();
        CHECK(f.focusedHandle() == link->handle);
    }
}
