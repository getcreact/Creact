#include "render/style/animation/keyframes.h"

#include <doctest/doctest.h>

#include <cstddef>
#include <optional>
#include <string>
#include <variant>

namespace creact::test {
    namespace {
        const std::string *stringProp(const Keyframes *kf, size_t stopIndex, const char *key) {
            if (!kf || stopIndex >= kf->stops.size()) return nullptr;

            for (const auto &pair: kf->stops[stopIndex].props) {
                if (pair.first == key) return std::get_if<std::string>(&pair.second);
            }

            return nullptr;
        }

        std::optional<std::string> firstStopString(const std::string &json, const char *name, const char *key) {
            KeyframeTable table;
            std::string err;
            REQUIRE_MESSAGE(table.loadFromJSON(json, &err), err);
            const std::string *value = stringProp(table.lookup(name), 0, key);
            if (!value) return std::nullopt;

            return *value;
        }

        std::string loadErrorOf(const std::string &json) {
            KeyframeTable table;
            std::string err;
            CHECK_FALSE(table.loadFromJSON(json, &err));

            return err;
        }

        std::string stringPropJson(const std::string &escapedValue) {
            return R"json({"fade":[{"offset":0,"props":{"s":")json" + escapedValue + R"json("}}]})json";
        }
    }

    TEST_CASE("keyframe parser: unicode escapes decode into UTF-8") {
        const std::string json = R"json({
  "fade": [
    {
      "offset": 0,
      "props": {
        "caption": "café",
        "ascii": "AB",
        "euro": "€9"
      }
    }
  ]
})json";

        CHECK(firstStopString(json, "fade", "caption") == "caf\xC3\xA9");
        CHECK(firstStopString(json, "fade", "ascii") == "AB");
        CHECK(firstStopString(json, "fade", "euro") == "\xE2\x82\xAC"
                                                       "9");
    }

    TEST_CASE("keyframe parser: unicode escapes decode in keyframe names") {
        const std::string json = R"json({ "fadé": [ { "offset": 1, "props": {} } ] })json";
        KeyframeTable t;
        REQUIRE(t.loadFromJSON(json, nullptr));

        CHECK(t.lookup("fad\xC3\xA9") != nullptr);
        CHECK(t.lookup("fadu00e9") == nullptr);
    }

    TEST_CASE("keyframe parser: the newline, tab and backslash escapes decode") {
        CHECK(firstStopString(stringPropJson(R"(x\ny\tz\\w)"), "fade", "s") == "x\ny\tz\\w");
    }

    TEST_CASE("keyframe parser: the carriage-return, backspace, form-feed and solidus escapes decode") {
        CHECK(firstStopString(stringPropJson(R"(p\rq\bt\fu\/v)"), "fade", "s") == "p\rq\bt\fu/v");
    }

    TEST_CASE("keyframe parser: a surrogate pair decodes into one 4-byte sequence") {
        CHECK(firstStopString(stringPropJson(R"(😀)"), "fade", "s") == "\xF0\x9F\x98\x80");
    }

    TEST_CASE("keyframe parser: an unpaired surrogate becomes the replacement character") {
        CHECK(firstStopString(stringPropJson(R"(\uD83Dx)"), "fade", "s") == "\xEF\xBF\xBDx");
        CHECK(firstStopString(stringPropJson(R"(\uDE00)"), "fade", "s") == "\xEF\xBF\xBD");
    }

    TEST_CASE("keyframe parser: an unknown escape is rejected instead of emitting the raw character") {
        const std::string json = stringPropJson(R"(x\qy)");
        KeyframeTable t;
        std::string err;

        CHECK_FALSE(t.loadFromJSON(json, &err));
        CHECK(err == "bad escape \\q");
        CHECK(t.lookup("fade") == nullptr);
    }

    TEST_CASE("keyframe parser: a non-hex or truncated unicode escape is rejected") {
        CHECK(loadErrorOf(stringPropJson(R"(\uZZZZ)")) == "bad \\u escape");
        CHECK_FALSE(loadErrorOf(R"json({"fade":[{"offset":0,"props":{"s":"\u12)json").empty());
    }

    TEST_CASE("keyframe parser: a leading-dot number is accepted") {
        const std::string json = R"json({ "a": [ { "offset": .5, "props": { "n": .25 } } ] })json";
        KeyframeTable t;
        REQUIRE(t.loadFromJSON(json, nullptr));
        const Keyframes *kf = t.lookup("a");
        REQUIRE(kf != nullptr);
        REQUIRE(kf->stops.size() == 1);
        CHECK(kf->stops[0].offset == doctest::Approx(0.5f));
    }

    TEST_CASE("keyframe parser: hex and infinity literals are rejected where a number belongs") {
        CHECK_FALSE(loadErrorOf(R"json({"fade":[{"offset":0x10,"props":{}}]})json").empty());
        CHECK_FALSE(loadErrorOf(R"json({"fade":[{"offset":inf,"props":{}}]})json").empty());
    }

    TEST_CASE("keyframe parser: a number that overflows to infinity is rejected as out of range") {
        const std::string err = loadErrorOf(R"json({"fade":[{"offset":1e400,"props":{}}]})json");
        CHECK(err.find("out of range") != std::string::npos);
    }

    TEST_CASE("keyframe parser: an offset with hundreds of digits is accepted") {
        const std::string json = R"json({"fade":[{"offset":0.)json" + std::string(400, '0') +
                                 R"json(5,"props":{}}]})json";
        KeyframeTable t;
        REQUIRE(t.loadFromJSON(json, nullptr));
        const Keyframes *kf = t.lookup("fade");
        REQUIRE(kf != nullptr);
        REQUIRE(kf->stops.size() == 1);
        CHECK(kf->stops[0].offset == doctest::Approx(0.0f));
    }

    TEST_CASE("keyframe parser: a malformed entry leaves no earlier entry behind") {
        const std::string json = R"json({"fade":[{"offset":0,"props":{}}],"slide":[{"offset":0x10,"props":{}}]})json";
        KeyframeTable t;
        std::string err;
        CHECK_FALSE(t.loadFromJSON(json, &err));
        CHECK(t.lookup("fade") == nullptr);
        CHECK(t.size() == 0);
    }
}
