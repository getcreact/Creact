#include <doctest/doctest.h>

#include "render/style/style_table.h"

#include <string>
#include <string_view>

namespace creact::test {
    namespace {
        bool load(StyleTable &table, std::string_view json, std::string *error) {
            return table.loadFromJSON(json, error);
        }
    }

    TEST_CASE("style table JSON: every JSON string escape is decoded") {
        constexpr const char *json = R"json({
  "esc\/ape": {
    "content": "a\"b\\c\/d\ne\tf\rg\bh\fi",
    "unicode": "caf\u00e9 \u20ac"
  }
})json";
        StyleTable t;
        std::string err;
        REQUIRE(load(t, json, &err));
        CHECK(err.empty());
        auto *e = t.lookup("esc/ape", StyleTable::State::Normal);
        REQUIRE(e != nullptr);
        REQUIRE(e->find("content") != nullptr);
        CHECK(std::get<std::string>(*e->find("content")) == "a\"b\\c/d\ne\tf\rg\bh\fi");
        REQUIRE(e->find("unicode") != nullptr);
        CHECK(std::get<std::string>(*e->find("unicode")) == "caf\xC3\xA9 \xE2\x82\xAC");
    }

    TEST_CASE("style table JSON: an unknown escape is rejected") {
        constexpr const char *json = R"json({ "a": { "s": "x\qy" } })json";
        StyleTable t;
        std::string err;
        CHECK_FALSE(load(t, json, &err));
        CHECK(err == "bad escape \\q");
    }

    TEST_CASE("style table JSON: a leading-dot number is accepted") {
        constexpr const char *json = R"json({ "a": { "opacity": .25 } })json";
        StyleTable t;
        std::string err;
        REQUIRE(load(t, json, &err));
        auto *e = t.lookup("a", StyleTable::State::Normal);
        REQUIRE(e != nullptr);
        REQUIRE(e->find("opacity") != nullptr);
        CHECK(std::get<double>(*e->find("opacity")) == doctest::Approx(0.25));
    }

    TEST_CASE("style table JSON: a hex literal where a number belongs is rejected") {
        constexpr const char *json = R"json({ "a": { "opacity": 0x10 } })json";
        StyleTable t;
        std::string err;
        CHECK_FALSE(load(t, json, &err));
        CHECK_FALSE(err.empty());
    }

    TEST_CASE("style table JSON: a nan literal where a number belongs is rejected") {
        constexpr const char *json = R"json({ "a": { "opacity": nan } })json";
        StyleTable t;
        std::string err;
        CHECK_FALSE(load(t, json, &err));
        CHECK_FALSE(err.empty());
    }

    TEST_CASE("style table JSON: a surrogate pair decodes into one 4-byte sequence") {
        constexpr const char *json = R"json({ "a": { "s": "\uD83D\uDE00" } })json";
        StyleTable t;
        std::string err;
        REQUIRE(load(t, json, &err));
        auto *e = t.lookup("a", StyleTable::State::Normal);
        REQUIRE(e != nullptr);
        REQUIRE(e->find("s") != nullptr);
        CHECK(std::get<std::string>(*e->find("s")) == "\xF0\x9F\x98\x80");
    }

    TEST_CASE("style table JSON: a non-hex unicode escape is rejected") {
        const std::string json = std::string(R"json({ "a": { "s": ")json") + "\\" + "uQQQQ" + R"json(" } })json";
        StyleTable t;
        std::string err;
        CHECK_FALSE(load(t, json, &err));
        CHECK(err == "bad \\u escape");
    }
}
