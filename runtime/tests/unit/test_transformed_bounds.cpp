#include <doctest/doctest.h>

#include "measure_scope.h"
#include "module_fixture.h"
#include "router_harness.h"
#include "text_draw_fixtures.h"

#include "creact/creact.h"
#include "host/host_tree.h"
#include "input/node_coordinates.h"

#include <cstring>
#include <string>
#include <vector>

namespace creact::test {
    namespace {
        constexpr const char *kScroller = R"({"width":400,"height":300,"overflowY":"auto"})";
        constexpr const char *kWrapper = R"({"marginTop":100,"marginLeft":50,"width":200,"height":100,"flexShrink":0,)"
                                         R"j("alignItems":"flex-start","transform":"translate(10px, 20px) scale(2)"})j";
        constexpr const char *kFiller = R"({"height":1000,"flexShrink":0})";

        struct TransformedField {
            RouterHarness h;
            MeasureScope measure{h.tree.layout};
            std::vector<TextInputArea> areas;
            PrimitiveNode *scroller = nullptr;
            PrimitiveNode *wrapper = nullptr;
            PrimitiveNode *field = nullptr;

            explicit TransformedField(const std::string &fieldProps) {
                scroller = h.tree.add(h.tree.root, kScroller);
                wrapper = h.tree.add(scroller, kWrapper);
                h.tree.add(scroller, kFiller);
                field = h.tree.add(wrapper, "{\"fontSize\":16" + fieldProps + "}", PrimitiveType::TextInput);
                h.tree.settle();
                REQUIRE_FALSE(wrapper->paint.transform.isIdentity());
                REQUIRE(field->layout.x == doctest::Approx(50.0f));
                REQUIRE(field->layout.y == doctest::Approx(100.0f));
                h.router->setTextInputSink([this](const TextInputArea &a) { areas.push_back(a); });
                h.router->setFocus(field);
                h.tick();
            }

            void type(const char *text) {
                h.send(textEvent(CREACT_EVENT_TEXT_INPUT, text));
                h.tick();
            }
        };
    }

    TEST_CASE("transformed bounds: the IME area of a field in a translated, scaled, scrolled parent") {
        TransformedField f(R"(,"width":100,"height":20)");
        REQUIRE_FALSE(f.areas.empty());
        CHECK(f.areas.back().active);
        CHECK(f.areas.back().x == doctest::Approx(-40.0f));
        CHECK(f.areas.back().y == doctest::Approx(70.0f));
        CHECK(f.areas.back().w == doctest::Approx(200.0f));
        CHECK(f.areas.back().h == doctest::Approx(40.0f));
        CHECK(f.areas.back().caret == doctest::Approx(0.0f));

        f.type("ab");
        CHECK(f.areas.back().caret == doctest::Approx(32.0f));

        f.scroller->layout.scrollY = 30.0f;
        f.h.tick();
        CHECK(f.areas.back().x == doctest::Approx(-40.0f));
        CHECK(f.areas.back().y == doctest::Approx(40.0f));
        CHECK(f.areas.back().caret == doctest::Approx(32.0f));

        const ScreenRect r = screenBounds(f.field);
        CHECK(f.areas.back().x == doctest::Approx(r.x));
        CHECK(f.areas.back().y == doctest::Approx(r.y));
        CHECK(f.areas.back().w == doctest::Approx(r.w));
        CHECK(f.areas.back().h == doctest::Approx(r.h));
    }

    TEST_CASE("transformed bounds: a multi-line field's IME area is its caret line, transformed") {
        TransformedField f(R"(,"width":100,"height":64,"multiline":true)");
        f.type("ab");
        f.h.send(keyEvent(CREACT_EVENT_KEY_DOWN, "Enter"));
        f.type("c");
        REQUIRE(f.field->paint.textValue == "ab\nc");
        REQUIRE_FALSE(f.areas.empty());
        const TextInputArea &a = f.areas.back();
        CHECK(a.x == doctest::Approx(-40.0f));
        CHECK(a.y == doctest::Approx(102.0f));
        CHECK(a.w == doctest::Approx(200.0f));
        CHECK(a.h == doctest::Approx(32.0f));
        CHECK(a.caret == doctest::Approx(16.0f));
    }

    TEST_CASE("transformed bounds: a rotated field's IME area is its axis-aligned bounds") {
        RouterHarness h;
        MeasureScope measure{h.tree.layout};
        std::vector<TextInputArea> areas;
        PrimitiveNode *field = h.tree.add(h.tree.root,
                                          R"({"fontSize":16,"marginLeft":100,"marginTop":100,)"
                                          R"j("width":100,"height":20,"transform":"rotate(90deg)"})j",
                                          PrimitiveType::TextInput);
        h.tree.settle();
        h.router->setTextInputSink([&areas](const TextInputArea &a) { areas.push_back(a); });
        h.router->setFocus(field);
        h.tick();

        REQUIRE_FALSE(areas.empty());
        CHECK(areas.back().x == doctest::Approx(140.0f));
        CHECK(areas.back().y == doctest::Approx(60.0f));
        CHECK(areas.back().w == doctest::Approx(20.0f));
        CHECK(areas.back().h == doctest::Approx(100.0f));
        CHECK(areas.back().caret >= 0.0f);
        CHECK(areas.back().caret <= areas.back().w);
    }

    TEST_CASE("transformed bounds: getNodeRect is the transformed, scrolled border box") {
        HostTree tree;
        installBrowserLayout(tree.layout());
        tree.createRoot();
        const auto make = [&tree](const char *type, const char *props) {
            return tree.createPrimitive(type, props, std::strlen(props));
        };
        const uint32_t scroller = make("box", kScroller);
        const uint32_t wrapper = make("box", kWrapper);
        const uint32_t filler = make("box", kFiller);
        const uint32_t child = make("box", R"({"width":40,"height":10})");
        tree.setRoot(scroller);
        tree.appendChild(scroller, wrapper);
        tree.appendChild(scroller, filler);
        tree.appendChild(wrapper, child);
        tree.layout().resolveInheritance(tree.root());
        tree.layout().calculate(tree.root(), 400.0f, 300.0f);
        REQUIRE(tree.nodeForHandle(wrapper));
        REQUIRE_FALSE(tree.nodeForHandle(wrapper)->paint.transform.isIdentity());

        const auto wrapped = tree.getNodeRect(wrapper);
        REQUIRE(wrapped);
        CHECK(wrapped->x == doctest::Approx(-40.0f));
        CHECK(wrapped->y == doctest::Approx(70.0f));
        CHECK(wrapped->w == doctest::Approx(400.0f));
        CHECK(wrapped->h == doctest::Approx(200.0f));

        const auto inner = tree.getNodeRect(child);
        REQUIRE(inner);
        CHECK(inner->x == doctest::Approx(-40.0f));
        CHECK(inner->y == doctest::Approx(70.0f));
        CHECK(inner->w == doctest::Approx(80.0f));
        CHECK(inner->h == doctest::Approx(20.0f));

        tree.nodeForHandle(scroller)->layout.scrollY = 25.0f;
        const auto scrolled = tree.getNodeRect(child);
        REQUIRE(scrolled);
        CHECK(scrolled->x == doctest::Approx(-40.0f));
        CHECK(scrolled->y == doctest::Approx(45.0f));

        const auto viewport = tree.getNodeRect(scroller);
        REQUIRE(viewport);
        CHECK(viewport->x == doctest::Approx(0.0f));
        CHECK(viewport->y == doctest::Approx(0.0f));
        CHECK(viewport->w == doctest::Approx(400.0f));
        CHECK(viewport->h == doctest::Approx(300.0f));

        CHECK_FALSE(tree.getNodeRect(0xFFFFu));
        tree.destroyAll();
    }

    TEST_CASE("transformed bounds: getNodeLayoutBox is the untransformed, unscrolled border box with its edges") {
        HostTree tree;
        installBrowserLayout(tree.layout());
        tree.createRoot();
        const auto make = [&tree](const char *type, const char *props) {
            return tree.createPrimitive(type, props, std::strlen(props));
        };
        const uint32_t scroller = make("box", kScroller);
        const uint32_t wrapper = make("box", kWrapper);
        const uint32_t filler = make("box", kFiller);
        const uint32_t child = make("box", R"({"width":40,"height":10,"borderWidth":2,"padding":3})");
        tree.setRoot(scroller);
        tree.appendChild(scroller, wrapper);
        tree.appendChild(scroller, filler);
        tree.appendChild(wrapper, child);
        tree.layout().resolveInheritance(tree.root());
        tree.layout().calculate(tree.root(), 400.0f, 300.0f);
        tree.nodeForHandle(scroller)->layout.scrollY = 25.0f;

        const auto wrapperBox = tree.getNodeLayoutBox(wrapper);
        REQUIRE(wrapperBox);
        CHECK(wrapperBox->x == doctest::Approx(50.0f));
        CHECK(wrapperBox->y == doctest::Approx(100.0f));
        CHECK(wrapperBox->w == doctest::Approx(200.0f));
        CHECK(wrapperBox->h == doctest::Approx(100.0f));

        const auto childBox = tree.getNodeLayoutBox(child);
        REQUIRE(childBox);
        CHECK(childBox->x == doctest::Approx(50.0f));
        CHECK(childBox->y == doctest::Approx(100.0f));
        CHECK(childBox->w == doctest::Approx(40.0f + 2.0f * (2.0f + 3.0f)));
        CHECK(childBox->border[3] == doctest::Approx(2.0f));
        CHECK(childBox->padding[0] == doctest::Approx(3.0f));

        CHECK_FALSE(tree.getNodeLayoutBox(0xFFFFu));
        tree.destroyAll();
    }
}
