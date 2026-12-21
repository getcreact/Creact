#include <doctest/doctest.h>

#include "skipped_cases.h"

#include <string>

namespace creact::test {
    TEST_CASE("skipped cases: each test case counts once, grouped by what was missing") {
        SkippedCases cases;
        cases.add(Missing::Gl, "blend", "no GL context");
        cases.add(Missing::Gl, "blend", "no GL context");
        cases.add(Missing::Gl, "clip", "no GL context");
        cases.add(Missing::SystemFont, "fallback", "no system font installed");

        CHECK(cases.count() == 3);
        CHECK(cases.countByKind().at("gl") == 2);
        CHECK(cases.countByKind().at("system-font") == 1);
    }

    TEST_CASE("skipped cases: the summary names every skipped test case with its reason") {
        SkippedCases cases;
        cases.add(Missing::Locale, "comma decimals", "no comma-decimal locale installed");
        const std::string summary = cases.summary();

        CHECK(summary.find("1 test case(s) skipped at run time, locale: 1") != std::string::npos);
        CHECK(summary.find("skipped (locale) comma decimals: no comma-decimal locale installed") != std::string::npos);
    }

    TEST_CASE("skipped cases: a limit is exceeded only by more skips than it allows") {
        SkippedCases cases;
        cases.add(Missing::Svg, "a", "built without CREACT_SVG");
        cases.add(Missing::Svg, "b", "built without CREACT_SVG");

        CHECK_FALSE(cases.exceeds(nullptr));
        CHECK_FALSE(cases.exceeds(""));
        CHECK_FALSE(cases.exceeds("2"));
        CHECK(cases.exceeds("1"));
        CHECK(cases.exceeds("0"));
        CHECK(cases.exceeds("many"));
    }

    TEST_CASE("skipped cases: every kind has its own require variable") {
        CHECK(std::string(requireVariable(Missing::Gl)) == "CREACT_REQUIRE_GL");
        CHECK(std::string(requireVariable(Missing::SystemFont)) == "CREACT_REQUIRE_SYSTEM_FONT");
        CHECK(std::string(requireVariable(Missing::Locale)) == "CREACT_REQUIRE_LOCALE");
        CHECK(std::string(requireVariable(Missing::Svg)) == "CREACT_REQUIRE_SVG");
    }

    TEST_CASE("skipped cases: a required skip fails naming the variable that requires it") {
        CHECK(requiredSkipFailure(Missing::Gl, "no GL 3.3 core context available") ==
              "no GL 3.3 core context available (CREACT_REQUIRE_GL is set, so this is a failure)");
    }
}
