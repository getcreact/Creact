#include "focus_traversal_fixture.h"
#include "router_harness.h"

#include <doctest/doctest.h>

#include <cstdint>
#include <string>
#include <vector>

namespace creact::test {
    namespace {
        void preventTabOn(RouterHarness &h, uint32_t handle) {
            const std::string script = "__cr_input.subscribe(function (h, json) {"
                                       "  var e = JSON.parse(json);"
                                       "  return h === " +
                                       std::to_string(handle) +
                                       " && e.type === 'keyDown' && e.key === 'Tab' ? 2 : 0;"
                                       "});";
            std::string err;
            REQUIRE(h.js->evalBundle(script, "<prevent-tab>", &err));
        }
    }

    TEST_CASE("focus traversal: Tab moves through text inputs and role=button nodes in tree order and wraps") {
        TabForm f;
        PrimitiveNode *a = f.field();
        PrimitiveNode *group = f.box(nullptr, R"({"width":300,"height":60})");
        f.box(group, R"({"width":50,"height":20})");
        PrimitiveNode *b = f.field(group);
        PrimitiveNode *button = f.box(nullptr, R"({"width":80,"height":20,"role":"button"})");
        f.h.tree.settle();

        CHECK(f.tab());
        CHECK(f.focusedHandle() == a->handle);
        f.tab();
        CHECK(f.focusedHandle() == b->handle);
        f.tab();
        CHECK(f.focusedHandle() == button->handle);
        f.tab();
        CHECK(f.focusedHandle() == a->handle);
    }

    TEST_CASE("focus traversal: Shift+Tab walks backwards and wraps from the first to the last") {
        TabForm f;
        PrimitiveNode *a = f.field();
        PrimitiveNode *b = f.field();
        PrimitiveNode *c = f.field();
        f.h.tree.settle();

        f.h.router->setFocus(b);
        f.shiftTab();
        CHECK(f.focusedHandle() == a->handle);
        f.shiftTab();
        CHECK(f.focusedHandle() == c->handle);
    }

    TEST_CASE("focus traversal: Shift+Tab with nothing focused lands on the last focusable node") {
        TabForm f;
        f.field();
        PrimitiveNode *last = f.field();
        f.h.tree.settle();

        f.shiftTab();
        CHECK(f.focusedHandle() == last->handle);
    }

    TEST_CASE("focus traversal: Tab from a pointer-focused plain node continues with the next focusable node after it") {
        TabForm f;
        f.field();
        PrimitiveNode *plain = f.box(nullptr, R"({"width":100,"height":20})");
        PrimitiveNode *after = f.field();
        f.h.tree.settle();

        f.h.router->setFocus(plain);
        f.tab();
        CHECK(f.focusedHandle() == after->handle);
    }

    TEST_CASE("focus traversal: Tab from a focused node that became disabled or display:none continues from its place in "
          "the tree") {
        TabForm f;
        PrimitiveNode *early = f.field(nullptr, R"(,"tabIndex":1)");
        PrimitiveNode *before = f.field();
        PrimitiveNode *current = f.field();
        PrimitiveNode *after = f.field();
        f.h.tree.settle();

        SUBCASE("disabled, forwards") {
            f.h.router->setFocus(current);
            f.h.tree.props(current, R"({"disabled":true})");
            f.tab();
            CHECK(f.focusedHandle() == after->handle);
        }

        SUBCASE("disabled, backwards") {
            f.h.router->setFocus(current);
            f.h.tree.props(current, R"({"disabled":true})");
            f.shiftTab();
            CHECK(f.focusedHandle() == before->handle);
        }

        SUBCASE("display:none, forwards") {
            f.h.router->setFocus(current);
            f.h.tree.props(current, R"({"display":"none"})");
            f.h.tree.settle();
            f.tab();
            CHECK(f.focusedHandle() == after->handle);
        }

        SUBCASE("the last node dropped out, forwards wraps to the first in tab order") {
            f.h.router->setFocus(after);
            f.h.tree.props(after, R"({"disabled":true})");
            f.tab();
            CHECK(f.focusedHandle() == early->handle);
        }
    }

    TEST_CASE("focus traversal: Tab with no focusable node leaves focus alone and reports the key unhandled") {
        TabForm f;
        f.box(nullptr, R"({"width":100,"height":20})");
        f.h.tree.settle();

        CHECK_FALSE(f.tab());
        CHECK(f.h.countAll("focus") == 0);
    }

    TEST_CASE("focus traversal: a Tab move fires keyDown on the old node, then blur, then focus, and starts text entry") {
        TabForm f;
        PrimitiveNode *a = f.field();
        PrimitiveNode *b = f.field();
        f.h.tree.settle();

        f.h.router->setFocus(a);
        f.h.clear();
        f.textInput.clear();
        f.tab();

        CHECK(f.h.typesFor(a->handle) == std::vector<std::string>{"keyDown", "blur"});
        CHECK(f.h.typesFor(b->handle) == std::vector<std::string>{"focus", "keyUp"});
        REQUIRE_FALSE(f.textInput.empty());
        CHECK(f.textInput.back().active);
        CHECK(f.textInput.back().y == doctest::Approx(b->layout.y));
    }

    TEST_CASE("focus traversal: an app that prevents the default of Tab keeps focus where it is") {
        TabForm f;
        PrimitiveNode *a = f.field();
        PrimitiveNode *b = f.field();
        f.h.tree.settle();
        preventTabOn(f.h, a->handle);

        f.h.router->setFocus(a);
        f.h.clear();
        f.tab();

        CHECK_FALSE(f.h.saw(a->handle, "blur"));
        CHECK_FALSE(f.h.saw(b->handle, "focus"));
        CHECK(f.focusedHandle() == a->handle);

        f.h.router->setFocus(b);
        f.tab();
        CHECK(f.focusedHandle() == a->handle);
    }

    TEST_CASE("focus traversal: stopPropagation alone does not cancel Tab, and Ctrl+Tab or Alt+Tab never move focus") {
        TabForm f;
        PrimitiveNode *a = f.field();
        PrimitiveNode *b = f.field();
        f.h.tree.settle();
        std::string err;
        REQUIRE(f.h.js->evalBundle("__cr_input.subscribe(function () { return 1; });", "<stop>", &err));

        f.h.router->setFocus(a);
        f.tab(CREACT_KMOD_CTRL);
        CHECK(f.focusedHandle() == a->handle);
        f.tab(CREACT_KMOD_ALT);
        CHECK(f.focusedHandle() == a->handle);
        f.tab();
        CHECK(f.focusedHandle() == b->handle);
    }
}
