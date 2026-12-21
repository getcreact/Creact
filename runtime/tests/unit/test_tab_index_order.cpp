#include "focus_traversal_fixture.h"

#include <doctest/doctest.h>

namespace creact::test {
    TEST_CASE("tab index order: tabIndex 0 makes any node focusable and positive tabIndex goes first, like the browser") {
        TabForm f;
        PrimitiveNode *a = f.field();
        PrimitiveNode *card = f.box(nullptr, R"({"width":100,"height":20,"tabIndex":0})");
        PrimitiveNode *early = f.field(nullptr, R"(,"tabIndex":1)");
        f.h.tree.settle();

        f.tab();
        CHECK(f.focusedHandle() == early->handle);
        f.tab();
        CHECK(f.focusedHandle() == a->handle);
        f.tab();
        CHECK(f.focusedHandle() == card->handle);
        f.tab();
        CHECK(f.focusedHandle() == early->handle);
    }

    TEST_CASE("tab index order: a string tabIndex counts like the number, and a non-numeric string is ignored") {
        TabForm f;
        PrimitiveNode *plain = f.field();
        f.field(nullptr, R"(,"tabIndex":"-1")");
        f.box(nullptr, R"({"width":100,"height":20,"tabIndex":"abc"})");
        PrimitiveNode *fieldWithJunk = f.field(nullptr, R"(,"tabIndex":"abc")");
        PrimitiveNode *card = f.box(nullptr, R"({"width":100,"height":20,"tabIndex":"0"})");
        PrimitiveNode *early = f.field(nullptr, R"(,"tabIndex":"1")");
        f.h.tree.settle();

        f.tab();
        CHECK(f.focusedHandle() == early->handle);
        f.tab();
        CHECK(f.focusedHandle() == plain->handle);
        f.tab();
        CHECK(f.focusedHandle() == fieldWithJunk->handle);
        f.tab();
        CHECK(f.focusedHandle() == card->handle);
        f.tab();
        CHECK(f.focusedHandle() == early->handle);
    }

    TEST_CASE("tab index order: positive values go in ascending order, equal values keep tree order") {
        TabForm f;
        PrimitiveNode *two = f.field(nullptr, R"(,"tabIndex":2)");
        PrimitiveNode *firstOne = f.field(nullptr, R"(,"tabIndex":1)");
        PrimitiveNode *zero = f.field();
        PrimitiveNode *secondOne = f.field(nullptr, R"(,"tabIndex":1)");
        f.h.tree.settle();

        f.tab();
        CHECK(f.focusedHandle() == firstOne->handle);
        f.tab();
        CHECK(f.focusedHandle() == secondOne->handle);
        f.tab();
        CHECK(f.focusedHandle() == two->handle);
        f.tab();
        CHECK(f.focusedHandle() == zero->handle);
        f.tab();
        CHECK(f.focusedHandle() == firstOne->handle);
    }

    TEST_CASE("tab index order: values beyond the int range clamp, huge values go after smaller positives and huge "
          "negatives are skipped") {
        TabForm f;
        PrimitiveNode *plain = f.field();
        PrimitiveNode *huge = f.field(nullptr, R"(,"tabIndex":1e300)");
        f.field(nullptr, R"(,"tabIndex":-1e300)");
        PrimitiveNode *hugeText = f.field(nullptr, R"(,"tabIndex":"99999999999999")");
        PrimitiveNode *one = f.field(nullptr, R"(,"tabIndex":1)");
        f.h.tree.settle();

        f.tab();
        CHECK(f.focusedHandle() == one->handle);
        f.tab();
        CHECK(f.focusedHandle() == huge->handle);
        f.tab();
        CHECK(f.focusedHandle() == hugeText->handle);
        f.tab();
        CHECK(f.focusedHandle() == plain->handle);
        f.tab();
        CHECK(f.focusedHandle() == one->handle);
    }

    TEST_CASE("tab index order: Shift+Tab goes from the first plain node to the last positive one, and from the first "
          "positive one to the last plain node") {
        TabForm f;
        PrimitiveNode *firstPositive = f.field(nullptr, R"(,"tabIndex":1)");
        PrimitiveNode *firstPlain = f.field();
        PrimitiveNode *lastPositive = f.field(nullptr, R"(,"tabIndex":2)");
        PrimitiveNode *lastPlain = f.field();
        f.h.tree.settle();

        f.h.router->setFocus(firstPlain);
        f.shiftTab();
        CHECK(f.focusedHandle() == lastPositive->handle);

        f.h.router->setFocus(firstPositive);
        f.shiftTab();
        CHECK(f.focusedHandle() == lastPlain->handle);
    }
}
