#include <doctest/doctest.h>

#include "ring_twin_fixture.h"

#include "protocol/command_ring.h"
#include "render/style/style_table.h"

#include <cstdint>
#include <string>

namespace creact::test {
    namespace {
        void loadStyles(StyleTable &table, const std::string &json) {
            std::string error;
            REQUIRE_MESSAGE(table.loadFromJSON(json, &error), error);
        }

        void checkSameTrees(RingTwins &twins) {
            twins.settle();
            const Diff diff = twins.diff();
            CHECK_MESSAGE(diff.same, "at " << diff.path << ": " << diff.what);
        }

        struct ClassedButton {
            StyleTable table;
            RingTwins twins{"box", &table};

            ClassedButton() {
                loadStyles(table, "{\"btn\":{\"width\":100,\"height\":30}}");

                RingEncoder e;
                e.define(ring::DefineKind::Value, ring::kDynamicValueBase, "btn");
                e.beginProps(1);
                e.strArr(twins.key("class"), {ring::kDynamicValueBase});
                e.endProps();
                REQUIRE(twins.decode(e));
                twins.setJson(R"({"class":["btn"]})");
            }

            void checkClassesCleared() {
                checkSameTrees(twins);
                CHECK(twins.decoded()->classNames.empty());
                CHECK(twins.decoded()->layout.w == doctest::Approx(twins.parsed()->layout.w));
            }
        };
    }

    TEST_CASE("command ring: a class named after a CSS colour still cascades") {
        StyleTable table;
        loadStyles(table, "{\"tan\":{\"width\":123,\"height\":45}}");
        RingTwins twins("box", &table);
        const uint32_t tanValue = ring::kDynamicValueBase;

        RingEncoder e;
        e.define(ring::DefineKind::Value, tanValue, "tan");
        e.beginProps(1);
        e.strId(twins.key("className"), tanValue);
        e.endProps();
        e.beginProps(1);
        e.utf8(twins.key("className"), "tan");
        e.endProps();
        REQUIRE(twins.decode(e));
        twins.setJson("{\"className\":\"tan\"}");

        checkSameTrees(twins);
        CHECK(twins.decoded()->layout.w == doctest::Approx(123.0f));
        CHECK(twins.parsed()->layout.w == doctest::Approx(123.0f));
    }

    TEST_CASE("command ring: class-name arrays drive the style cascade like JSON") {
        StyleTable table;
        loadStyles(table, "{\"btn\":{\"width\":100,\"height\":30,\"backgroundColor\":\"#111827\"},"
                          "\"tall\":{\"height\":60}}");
        RingTwins twins("box", &table);
        const uint32_t btnValue = ring::kDynamicValueBase;
        const uint32_t tallValue = ring::kDynamicValueBase + 1;

        RingEncoder e;
        e.define(ring::DefineKind::Value, btnValue, "btn");
        e.define(ring::DefineKind::Value, tallValue, "tall");
        e.beginProps(1);
        e.strArr(twins.key("class"), {btnValue, tallValue});
        e.endProps();
        REQUIRE(twins.decode(e));
        twins.setJson("{\"class\":[\"btn\",\"tall\"]}");

        checkSameTrees(twins);
        CHECK(twins.decoded()->layout.w == doctest::Approx(100.0f));
        CHECK(twins.decoded()->layout.h == doctest::Approx(60.0f));
    }

    TEST_CASE("command ring: a null class entry clears the classes like JSON") {
        ClassedButton button;
        RingEncoder e;
        e.beginProps(1);
        e.null(button.twins.key("class"));
        e.endProps();
        REQUIRE(button.twins.decode(e));
        button.twins.setJson(R"({"class":null})");

        button.checkClassesCleared();
    }

    TEST_CASE("command ring: an empty class array clears the classes like JSON") {
        ClassedButton button;
        RingEncoder e;
        e.beginProps(1);
        e.strArr(button.twins.key("class"), {});
        e.endProps();
        REQUIRE(button.twins.decode(e));
        button.twins.setJson(R"({"class":[]})");

        button.checkClassesCleared();
    }
}
