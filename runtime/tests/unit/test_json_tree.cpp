#include "core/json_tree.h"

#include <doctest/doctest.h>

#include <optional>
#include <string>

namespace creact::test {
    TEST_CASE("json tree: objects keep their fields in order with typed values") {
        const std::optional<JsonNode> root = parseJsonTree(R"({"b": 2, "a": "x", "list": [1, true, null], "o": {}})");
        REQUIRE(root);
        REQUIRE(root->is(JsonNode::Kind::Object));
        REQUIRE(root->fields.size() == 4);
        CHECK(root->fields[0].name == "b");
        CHECK(root->fields[1].name == "a");
        CHECK(root->field("b")->number == 2);
        CHECK(root->field("a")->text == "x");

        const JsonNode *list = root->field("list");
        REQUIRE(list);
        REQUIRE(list->items.size() == 3);
        CHECK(list->items[0].is(JsonNode::Kind::Number));
        CHECK(list->items[1].is(JsonNode::Kind::Other));
        CHECK(list->items[2].is(JsonNode::Kind::Other));
        CHECK(root->field("o")->is(JsonNode::Kind::Object));
        CHECK(root->field("missing") == nullptr);
    }

    TEST_CASE("json tree: the first of duplicate keys wins") {
        const std::optional<JsonNode> root = parseJsonTree(R"({"k": 1, "k": 2})");
        REQUIRE(root);
        CHECK(root->field("k")->number == 1);
    }

    TEST_CASE("json tree: string escapes are decoded") {
        const std::optional<JsonNode> root = parseJsonTree(R"(["a\"b\\c\n", "é"])");
        REQUIRE(root);
        CHECK(root->items[0].text == "a\"b\\c\n");
        CHECK(root->items[1].text == "\xc3\xa9");
    }

    TEST_CASE("json tree: scalars at the top level parse") {
        CHECK(parseJsonTree("  42 ")->number == 42);
        CHECK(parseJsonTree("\"s\"")->text == "s");
        CHECK(parseJsonTree("null")->is(JsonNode::Kind::Other));
    }

    TEST_CASE("json tree: nesting deeper than the limit fails") {
        std::string error;
        CHECK(parseJsonTree(std::string(32, '[') + std::string(32, ']')));
        CHECK_FALSE(parseJsonTree(std::string(40, '[') + std::string(40, ']'), &error));
        CHECK(error == "nested too deep");
    }

    TEST_CASE("json tree: trailing data and broken input fail with an error") {
        std::string error;
        CHECK_FALSE(parseJsonTree(R"({"faces":[]} garbage)", &error));
        CHECK(error.find("unexpected data after the document") != std::string::npos);

        error.clear();
        CHECK_FALSE(parseJsonTree(R"({"a":1}{"b":2})", &error));
        CHECK_FALSE(error.empty());

        error.clear();
        CHECK_FALSE(parseJsonTree(R"({"a": [1, 2)", &error));
        CHECK_FALSE(error.empty());

        CHECK_FALSE(parseJsonTree(""));
        CHECK(parseJsonTree("{}  \n"));
    }
}
