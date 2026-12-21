#include <doctest/doctest.h>

#include "layout/text_metrics.h"
#include "render/primitive_node.h"

#include <string>
#include <variant>

namespace creact::test {
    TEST_CASE("primitive node: every primitive type round-trips through its tag name") {
        for (const auto t:
             {PrimitiveType::Box, PrimitiveType::Text, PrimitiveType::Image, PrimitiveType::NineSlice,
              PrimitiveType::Sprite, PrimitiveType::TextInput, PrimitiveType::Svg}) {
            CHECK(primitiveTypeFromString(primitiveTypeToString(t)) == t);
        }

        CHECK(std::string(primitiveTypeToString(PrimitiveType::TextInput)) == "textinput");
    }

    TEST_CASE("primitive node: an unknown or missing type name reads as a box") {
        CHECK(primitiveTypeFromString("unknown") == PrimitiveType::Box);
        CHECK(primitiveTypeFromString(nullptr) == PrimitiveType::Box);
    }

    TEST_CASE("primitive node: the prop map finds each set value with its type and null for a missing key") {
        PropMap m;
        m.set("color", std::string("white"));
        m.set("size", 42.0);
        m.set("loud", true);

        CHECK(m.size() == 3);
        REQUIRE(m.find("color") != nullptr);
        REQUIRE(m.find("size") != nullptr);
        REQUIRE(m.find("loud") != nullptr);
        CHECK(m.find("nope") == nullptr);

        CHECK(std::get<std::string>(*m.find("color")) == "white");
        CHECK(std::get<double>(*m.find("size")) == 42.0);
        CHECK(std::get<bool>(*m.find("loud")) == true);
    }

    TEST_CASE("primitive node: setting a prop map key again overwrites it without growing") {
        PropMap m;
        m.set("k", 1.0);
        m.set("k", 2.0);

        CHECK(m.size() == 1);
        CHECK(std::get<double>(*m.find("k")) == 2.0);
    }

    TEST_CASE("primitive node: erase removes one prop map key and clear removes them all") {
        PropMap m;
        m.set("a", 1.0);
        m.set("b", 2.0);
        m.erase("a");

        CHECK(m.size() == 1);
        CHECK(m.find("a") == nullptr);
        CHECK(m.find("b") != nullptr);

        m.clear();
        CHECK(m.size() == 0);
        CHECK(m.find("b") == nullptr);
    }

    TEST_CASE("primitive node: the line advance honours the line height unit") {
        PrimitiveNode::Paint p;
        CHECK(creact::resolveLineAdvance(p.lineHeightUnit, p.lineHeightValue, 16.0f, 19.0f) == doctest::Approx(19.0f));

        p.lineHeightUnit = creact::LineHeightUnit::Multiplier;
        p.lineHeightValue = 1.5f;
        CHECK(creact::resolveLineAdvance(p.lineHeightUnit, p.lineHeightValue, 16.0f, 19.0f) == doctest::Approx(24.0f));

        p.lineHeightUnit = creact::LineHeightUnit::Px;
        p.lineHeightValue = 30.0f;
        CHECK(creact::resolveLineAdvance(p.lineHeightUnit, p.lineHeightValue, 16.0f, 19.0f) == doctest::Approx(30.0f));
    }
}
