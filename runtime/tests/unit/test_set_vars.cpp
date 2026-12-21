#include "engine_test_support.h"
#include "file_fixtures.h"
#include "scoped_numeric_locale.h"
#include "skipped_cases.h"

#include <doctest/doctest.h>

#include <string>

namespace creact::test {
    TEST_CASE("set vars: numbers are formatted like JS String(n)") {
        EngineFixture f;
        const std::string cases = readFile(CREACT_VAR_NUMBER_FIXTURE);
        REQUIRE_FALSE(cases.empty());
        std::string err;
        const bool ok = f.eval(
            "const cases = " + cases +
                ";"
                "__cr_engine.setVars(JSON.stringify(Object.fromEntries(cases.map(({value}, i) => ['--v' + i, value]))));"
                "const wrong = cases.map(({text}, i) => __cr_vars['v' + i] === text ? null"
                "  : `${text}: got ${__cr_vars['v' + i]}`).filter(Boolean);"
                "if (wrong.length) throw new Error(wrong.join('; '));",
            &err);
        CHECK_MESSAGE(ok, err);
    }

    TEST_CASE("set vars: number formatting ignores a comma-decimal C locale") {
        ScopedNumericLocale commaDecimals;
        if (!commaDecimals.active()) {
            CREACT_SKIP_CASE(Locale, "no comma-decimal locale installed");
        }

        EngineFixture f;
        REQUIRE(f.eval("__cr_engine.setVars('{\"half\":5e-1,\"big\":12345675e-1}');"));
        CHECK(f.holds("__cr_vars.half === '0.5'"));
        CHECK(f.holds("__cr_vars.big === '1234567.5'"));
    }
}
