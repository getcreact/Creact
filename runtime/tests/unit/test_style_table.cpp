#include <doctest/doctest.h>

#include "render/style/style_table.h"

#include <string>
#include <string_view>

namespace creact::test {
    namespace {
        bool load(StyleTable &table, std::string_view json, std::string *error = nullptr) {
            return table.loadFromJSON(json, error);
        }

        constexpr const char *kSampleJSON = R"json({
  "btn-primary": {
    "backgroundColor": "#3b82f6",
    "paddingY": 12,
    "paddingX": 20,
    "borderRadius": 8
  },
  "btn-primary:hover": {
    "backgroundColor": "#2563eb"
  },
  "title": {
    "color": "#f8fafc",
    "fontSize": 28,
    "fontWeight": 700,
    "uppercase": true
  }
})json";
    }

    TEST_CASE("style table: a creact-styles.json file loads every class with its props") {
        StyleTable t;
        std::string err;
        REQUIRE(load(t, kSampleJSON, &err));
        CHECK(err.empty());
        CHECK(t.size() == 3);

        auto *btn = t.lookup("btn-primary", StyleTable::State::Normal);
        REQUIRE(btn != nullptr);
        REQUIRE(btn->find("backgroundColor") != nullptr);
        REQUIRE(btn->find("paddingY") != nullptr);
        CHECK(std::get<double>(*btn->find("paddingY")) == 12.0);
        CHECK(std::get<double>(*btn->find("paddingX")) == 20.0);
        CHECK(std::get<double>(*btn->find("borderRadius")) == 8.0);
    }

    TEST_CASE("style table: a :hover rule is a state entry of its class, absent states stay empty") {
        StyleTable t;
        REQUIRE(load(t, kSampleJSON));

        auto *hov = t.lookup("btn-primary", StyleTable::State::Hover);
        REQUIRE(hov != nullptr);
        REQUIRE(hov->find("backgroundColor") != nullptr);

        CHECK(t.lookup("btn-primary", StyleTable::State::Active) == nullptr);
        CHECK(t.lookup("btn-primary", StyleTable::State::Focus) == nullptr);
    }

    TEST_CASE("style table: an unknown class has no entry") {
        StyleTable t;
        REQUIRE(load(t, kSampleJSON));
        CHECK(t.lookup("does-not-exist", StyleTable::State::Normal) == nullptr);
    }

    TEST_CASE("style table: malformed JSON fails with an error message") {
        StyleTable t;
        std::string err;
        const char *bad = "{ this isn't json }";
        CHECK_FALSE(load(t, bad, &err));
        CHECK_FALSE(err.empty());
    }

    TEST_CASE("style table: booleans, numbers and colour strings keep their types") {
        StyleTable t;
        REQUIRE(load(t, kSampleJSON));
        auto *title = t.lookup("title", StyleTable::State::Normal);
        REQUIRE(title != nullptr);
        REQUIRE(title->find("color") != nullptr);
        CHECK(std::holds_alternative<creact::Color>(*title->find("color")));
        REQUIRE(title->find("fontSize") != nullptr);
        CHECK(std::get<double>(*title->find("fontSize")) == 28.0);
        REQUIRE(title->find("uppercase") != nullptr);
        CHECK(std::get<bool>(*title->find("uppercase")));
    }

    TEST_CASE("style table: empty input fails with an error message") {
        StyleTable t;
        std::string err;
        CHECK_FALSE(t.loadFromJSON({}, &err));
        CHECK_FALSE(err.empty());
    }

    TEST_CASE("style table: clearing drops every entry") {
        StyleTable t;
        REQUIRE(load(t, kSampleJSON));
        REQUIRE(t.size() == 3);
        t.clear();
        CHECK(t.size() == 0);
        CHECK(t.lookup("btn-primary", StyleTable::State::Normal) == nullptr);
    }

    TEST_CASE("style table: cascade metadata is read apart from the props") {
        constexpr const char *json = R"json({
  "a": { "width": 1, "color": null, "_rank": 4, "_important": ["width"] },
  "b": { "width": 2, "height": 3, "_rank": { "width": 5 } }
})json";
        StyleTable t;
        std::string err;
        REQUIRE(load(t, json, &err));
        auto *a = t.lookup("a", StyleTable::State::Normal);
        REQUIRE(a != nullptr);
        CHECK(a->find("_rank") == nullptr);
        CHECK(a->find("_important") == nullptr);
        REQUIRE(a->find("color") != nullptr);
        CHECK(std::holds_alternative<std::monostate>(*a->find("color")));
        CHECK(a->rankOf("width") == 4);
        CHECK(a->rankOf("color") == 4);
        CHECK(a->isImportant("width"));
        CHECK_FALSE(a->isImportant("color"));

        auto *b = t.lookup("b", StyleTable::State::Normal);
        REQUIRE(b != nullptr);
        CHECK(b->rankOf("width") == 5);
        CHECK(b->rankOf("height") == 0);
    }

    TEST_CASE("style table: ancestor rules and element variables it cannot apply are skipped") {
        constexpr const char *json = R"json({
  "card": {
    "backgroundColor": "var(--bg)",
    "--bg": "#000000",
    "_local": ["--bg"],
    "_rank": 1
  },
  ".dark .card": {
    "color": "#ffffff",
    "_target": "card",
    "_when": {"self": ["x"], "up": [{"classes": ["dark"], "state": "hover", "child": true}]}
  }
})json";
        StyleTable t;
        std::string err;
        REQUIRE(load(t, json, &err));
        CHECK(err.empty());
        CHECK(t.size() == 1);

        auto *card = t.lookup("card", StyleTable::State::Normal);
        REQUIRE(card != nullptr);
        CHECK(card->find("backgroundColor") != nullptr);
        CHECK(card->find("--bg") == nullptr);
        CHECK(card->find("_local") == nullptr);
        CHECK(card->rank == 1);
        CHECK(t.lookup(".dark .card", StyleTable::State::Normal) == nullptr);
    }
}
