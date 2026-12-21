#include "router_harness.h"

#include "input/router.h"

#include <doctest/doctest.h>

#include <vector>

namespace creact::test {
    TEST_CASE("router text input sink: focusing a text field starts text input and blurring stops it") {
        RouterTree f;
        PrimitiveNode *box = f.add(f.root, R"({"width":100,"height":100})");
        PrimitiveNode *field = f.add(f.root, R"({"width":180,"height":30})", PrimitiveType::TextInput);
        f.settle(400.0f, 300.0f);
        std::vector<TextInputArea> seen;
        InputRouter router(nullptr);
        router.setTextInputSink([&seen](const TextInputArea &area) { seen.push_back(area); });
        router.setTreeRoot(f.root);
        seen.clear();

        router.setFocus(field);
        REQUIRE(seen.size() == 1);
        CHECK(seen.back().active);
        CHECK(seen.back().w == doctest::Approx(field->layout.w));
        CHECK(seen.back().h == doctest::Approx(field->layout.h));

        router.setFocus(box);
        REQUIRE(seen.size() == 2);
        CHECK_FALSE(seen.back().active);

        router.tick(1.0f / 60.0f, 400.0f, 300.0f);
        CHECK(seen.size() == 2);
    }

    TEST_CASE("router text input sink: the text input area follows ancestor scroll offsets") {
        RouterHarness h;
        PrimitiveNode *scroller = h.tree.add(h.tree.root, R"({"width":200,"height":100,"overflow":"scroll"})");
        h.tree.add(scroller, R"({"width":200,"height":150})");
        PrimitiveNode *field = h.tree.add(scroller, R"({"width":200,"height":30})", PrimitiveType::TextInput);
        h.tree.settle();
        scroller->layout.scrollY = 80.0f;
        std::vector<TextInputArea> seen;
        h.router->setTextInputSink([&seen](const TextInputArea &area) { seen.push_back(area); });

        h.router->setFocus(field);

        REQUIRE_FALSE(seen.empty());
        CHECK(seen.back().active);
        CHECK(seen.back().y == doctest::Approx(field->layout.y - 80.0f));
    }
}
