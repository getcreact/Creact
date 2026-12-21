#include "core/json_scan.h"
#include "core/strtod.h"
#include "render/primitive_node.h"

#include <doctest/doctest.h>

#include <cmath>
#include <cstring>
#include <string>
#include <variant>

namespace creact::test {
    namespace {
        struct Scanner final : creact::JsonScanner {
            using creact::JsonScanner::JsonScanner;

            explicit Scanner(const char *json) : creact::JsonScanner(json, std::strlen(json)) {}

            bool scalar(PropValue *out, bool *wasNull) { return parseScalar<PropValue, Color>(out, wasNull); }
        };
    }

    TEST_CASE("json scan: a non-null scalar clears the null flag") {
        const char *cases[] = {"42", "\"text\"", "true", "false", "-0.5"};
        for (const char *json: cases) {
            CAPTURE(json);
            Scanner sc(json);
            PropValue v;
            bool wasNull = true;
            REQUIRE(sc.scalar(&v, &wasNull));
            CHECK_FALSE(wasNull);
        }
    }

    TEST_CASE("json scan: an explicit null sets the null flag and leaves the value empty") {
        Scanner sc("null");
        PropValue v;
        bool wasNull = false;
        REQUIRE(sc.scalar(&v, &wasNull));
        CHECK(wasNull);
        CHECK(std::holds_alternative<std::monostate>(v));
    }

    TEST_CASE("json scan: a null does not leak into the scalar that follows it") {
        Scanner sc("null 7");
        PropValue first;
        bool wasNull = false;
        REQUIRE(sc.scalar(&first, &wasNull));
        REQUIRE(wasNull);

        PropValue second;
        REQUIRE(sc.scalar(&second, &wasNull));
        CHECK_FALSE(wasNull);
        CHECK(std::get<double>(second) == doctest::Approx(7.0));
    }

    TEST_CASE("json scan: a number whose exponent overflows an int saturates and is out of range") {
        char *end = nullptr;
        const char *huge = "1e3000000000";
        CHECK(std::isinf(creact::parseDecimal(huge, &end)));
        CHECK(end == huge + std::strlen(huge));
        CHECK(creact::parseDecimal("1e-3000000000", nullptr) == 0.0);
        CHECK(creact::parseDecimal("-2.5e3", nullptr) == -2500.0);
        CHECK(creact::parseDecimal("7e-2", nullptr) == doctest::Approx(0.07));

        creact::JsonScanner scanner(huge, std::strlen(huge));
        double out = 0.0;
        CHECK_FALSE(scanner.parseNumber(&out));
        CHECK(scanner.err.find("out of range") != std::string::npos);
    }

    TEST_CASE("json scan: a fraction longer than a double can hold stays finite") {
        const std::string longFraction = "0." + std::string(400, '5');
        const double value = creact::parseDecimal(longFraction.c_str(), nullptr);
        CHECK(std::isfinite(value));
        CHECK(value == doctest::Approx(0.5555555555));

        const std::string tiny = "0." + std::string(305, '0') + "1";
        CHECK(creact::parseDecimal(tiny.c_str(), nullptr) / 1e-306 == doctest::Approx(1.0));
    }

    TEST_CASE("json scan: a zero with a huge exponent reads as zero") {
        CHECK(creact::parseDecimal("0e400", nullptr) == 0.0);
        CHECK(creact::parseDecimal("-0.0e3000000000", nullptr) == 0.0);

        const char *json = "0e400";
        creact::JsonScanner scanner(json, std::strlen(json));
        double out = 1.0;
        CHECK(scanner.parseNumber(&out));
        CHECK(out == 0.0);
    }
}
