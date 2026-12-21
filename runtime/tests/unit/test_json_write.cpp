#include "core/json_write.h"

#include <doctest/doctest.h>

#include <array>
#include <limits>
#include <string>
#include <vector>

namespace creact::test {
    TEST_CASE("json write: an empty object is just braces") {
        CHECK(JsonObject().str() == "{}");
    }

    TEST_CASE("json write: object fields are separated by commas") {
        JsonObject json;
        json.integer("a", 1);
        json.boolean("b", true);
        json.string("c", "x");

        CHECK(json.str() == R"({"a":1,"b":true,"c":"x"})");
    }

    TEST_CASE("json write: nested objects keep their own commas") {
        JsonObject inner;
        inner.integer("x", 1);
        inner.integer("y", 2);

        JsonObject outer;
        outer.object("inner", inner);
        outer.integer("z", 3);

        CHECK(outer.str() == R"({"inner":{"x":1,"y":2},"z":3})");
    }

    TEST_CASE("json write: strings escape quotes and backslashes and drop control characters") {
        JsonObject json;
        json.string("s", "a\"b\\c\n");

        CHECK(json.str() == R"({"s":"a\"b\\c"})");
    }

    TEST_CASE("json write: non-finite numbers are written as zero") {
        JsonObject json;
        json.number("inf", std::numeric_limits<float>::infinity());
        json.fixed("nan", std::numeric_limits<float>::quiet_NaN(), 2);

        CHECK(json.str() == R"({"inf":0,"nan":0.00})");
    }

    TEST_CASE("json write: verbatim strings escape control characters instead of dropping them") {
        JsonObject json;
        json.verbatimString("s", "a\"b\\c\nd\re\tf\x01");

        CHECK(json.str() == R"({"s":"a\"b\\c\nd\re\tf\u0001"})");
    }

    TEST_CASE("json write: an empty string array is just brackets") {
        JsonObject json;
        json.stringArray("a", std::vector<std::string>{});

        CHECK(json.str() == R"({"a":[]})");
    }

    TEST_CASE("json write: string arrays quote, escape and separate their items") {
        JsonObject json;
        json.integer("n", 1);
        json.stringArray("a", std::vector<std::string>{"x", "y\"z"});
        json.boolean("b", false);

        CHECK(json.str() == R"({"n":1,"a":["x","y\"z"],"b":false})");
    }

    TEST_CASE("json write: string arrays accept fixed-size arrays") {
        JsonObject json;
        const std::array<std::string, 2> values{"fine", "coarse"};
        json.stringArray("a", values);

        CHECK(json.str() == R"({"a":["fine","coarse"]})");
    }
}
