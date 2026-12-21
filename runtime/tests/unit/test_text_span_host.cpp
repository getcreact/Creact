#include <doctest/doctest.h>

#include "module_fixture.h"
#include "text_span_fixture.h"

#include "host/host_tree.h"

#include <string>

namespace creact::test {
    TEST_CASE("text span host: the host binds spans from textRuns and destroys them with their text node") {
        creact::HostTree tree;
        installBrowserLayout(tree.layout());
        tree.createRoot();
        const uint32_t outer = tree.createPrimitive("text", "", 0);
        const uint32_t inner = tree.createPrimitive("text", "", 0);
        const std::string props = R"({"text":"a bc","textRuns":")" + runsOf({{outer, -1, 2, 4}, {inner, 0, 3, 4}}) +
                                  "\"}";
        const uint32_t text = tree.createPrimitive("text", props.c_str(), props.size());
        tree.setRoot(text);

        PrimitiveNode *t = tree.nodeForHandle(text);
        PrimitiveNode *o = tree.nodeForHandle(outer);
        PrimitiveNode *i = tree.nodeForHandle(inner);
        REQUIRE(t);
        REQUIRE(o);
        REQUIRE(i);
        CHECK(o->parent == t);
        CHECK(i->parent == o);
        REQUIRE(t->paint.text.spans.size() == 2);
        CHECK(t->paint.text.spans[1].byteStart == 3);
        CHECK(t->children.empty());

        const std::string longer = R"({"text":"é bc"})";
        tree.setProps(text, longer.c_str(), longer.size());
        CHECK(t->paint.text.spans[1].byteStart == 4);

        tree.destroyPrimitive(outer);
        CHECK(tree.nodeForHandle(outer) == nullptr);
        CHECK(tree.nodeForHandle(inner) == nullptr);
        CHECK(t->paint.text.spans[0].node == nullptr);

        const uint32_t again = tree.createPrimitive("text", "", 0);
        const std::string rebind = R"({"textRuns":")" + runsOf({{again, -1, 0, 1}}) + "\"}";
        tree.setProps(text, rebind.c_str(), rebind.size());
        REQUIRE(tree.nodeForHandle(again));
        CHECK(tree.nodeForHandle(again)->parent == t);
        tree.destroyPrimitive(text);
        CHECK(tree.nodeForHandle(again) == nullptr);
        tree.destroyAll();
    }

    TEST_CASE("text span host: rebinding one text node's spans restyles only that text node") {
        creact::HostTree tree;
        installBrowserLayout(tree.layout());
        tree.createRoot();
        const auto create = [&tree](const char *type, const std::string &json) {
            return tree.createPrimitive(type, json.c_str(), json.size());
        };
        const uint32_t box = create("box", R"({"color":"#ff0000"})");
        const uint32_t span = tree.createPrimitive("text", "", 0);
        const uint32_t text = create("text", R"({"text":"a bc","textRuns":")" + runsOf({{span, -1, 2, 4}}) + "\"}");
        const uint32_t other = create("text", R"({"text":"x"})");
        tree.appendChild(box, text);
        tree.appendChild(box, other);
        tree.setRoot(box);
        PrimitiveNode *root = tree.nodeForHandle(box);
        REQUIRE(root);
        tree.layout().resolveInheritance(root);

        PrimitiveNode *untouched = tree.nodeForHandle(other);
        REQUIRE(untouched);
        REQUIRE(untouched->paint.textColor.r == doctest::Approx(1.0f));
        untouched->paint.textColor = Color{0.0f, 0.0f, 1.0f, 1.0f};

        const std::string rebind = R"({"text":"a bcd","textRuns":")" + runsOf({{span, -1, 2, 5}}) + "\"}";
        tree.setProps(text, rebind.c_str(), rebind.size());
        tree.layout().resolveInheritance(root);

        CHECK(untouched->paint.textColor.b == doctest::Approx(1.0f));
        CHECK(tree.nodeForHandle(span)->paint.textColor.r == doctest::Approx(1.0f));
        tree.destroyAll();
    }

    TEST_CASE("text span host: decoded props bind spans once, later decoded props leave them bound") {
        creact::HostTree tree;
        installBrowserLayout(tree.layout());
        tree.createRoot();
        const uint32_t outer = tree.createPrimitive("text", "", 0);
        const uint32_t inner = tree.createPrimitive("text", "", 0);
        const uint32_t text = tree.createPrimitive("text", "", 0);
        tree.setRoot(text);
        tree.layout().takeDirty();

        PropMap runs;
        runs.set("text", std::string("a bc"));
        runs.set("textRuns", runsOf({{outer, -1, 2, 4}, {inner, 0, 3, 4}}));
        tree.setPropsDecoded(text, runs, nullptr);

        PrimitiveNode *t = tree.nodeForHandle(text);
        PrimitiveNode *o = tree.nodeForHandle(outer);
        PrimitiveNode *i = tree.nodeForHandle(inner);
        REQUIRE(t);
        REQUIRE(o);
        REQUIRE(i);
        CHECK(o->parent == t);
        CHECK(i->parent == o);
        CHECK_FALSE(t->paint.text.spansDirty);
        CHECK(tree.layout().isDirty());

        PropMap opacity;
        opacity.set("opacity", 0.5);
        tree.setPropsDecoded(text, opacity, nullptr);
        CHECK_FALSE(t->paint.text.spansDirty);
        CHECK(o->parent == t);
        CHECK(i->parent == o);
        tree.destroyAll();
    }
}
