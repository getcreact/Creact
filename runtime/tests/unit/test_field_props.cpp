#include <doctest/doctest.h>

#include "text_edit/field_props.h"

#include <limits>
#include <optional>
#include <string>
#include <utility>

namespace creact::test {
    using namespace creact::text_edit;

    namespace {
        PrimitiveNode nodeWith(const char *key, PropValue value) {
            PrimitiveNode n;
            n.props.set(key, std::move(value));

            return n;
        }

        std::optional<double> numberOf(PropValue value) {
            return numberProp(nodeWith("n", std::move(value)), "n");
        }

        bool boolOf(PropValue value) {
            return boolProp(nodeWith("b", std::move(value)), "b");
        }
    }

    TEST_CASE("field props: stringProp and propIs read string props only") {
        const PrimitiveNode n = nodeWith("type", std::string("password"));
        REQUIRE(stringProp(n, "type"));
        CHECK(*stringProp(n, "type") == "password");
        CHECK(stringProp(n, "missing") == nullptr);
        CHECK(stringProp(nodeWith("type", 3.0), "type") == nullptr);

        CHECK(propIs(n, "type", "password"));
        CHECK_FALSE(propIs(n, "type", "text"));
        CHECK_FALSE(propIs(n, "missing", "password"));
    }

    TEST_CASE("field props: boolProp is a bool or any string but false") {
        CHECK(boolOf(true));
        CHECK_FALSE(boolOf(false));
        CHECK(boolOf(std::string("true")));
        CHECK(boolOf(std::string("")));
        CHECK_FALSE(boolOf(std::string("false")));
        CHECK_FALSE(boolOf(1.0));
        CHECK_FALSE(boolProp(PrimitiveNode{}, "b"));
    }

    TEST_CASE("field props: numberProp reads finite numbers and fully numeric strings") {
        CHECK(numberOf(12.0) == 12.0);
        CHECK(numberOf(std::string("12")) == 12.0);
        CHECK(numberOf(std::string("1.5")) == 1.5);
        CHECK(numberOf(std::string("-3")) == -3.0);
        CHECK(numberOf(std::string("2e3")) == 2000.0);
    }

    TEST_CASE("field props: numberProp rejects partial, padded, hex and non-finite values") {
        CHECK_FALSE(numberOf(std::string("12px")));
        CHECK_FALSE(numberOf(std::string("")));
        CHECK_FALSE(numberOf(std::string(" 3")));
        CHECK_FALSE(numberOf(std::string("3 ")));
        CHECK_FALSE(numberOf(std::string("0x10")));
        CHECK_FALSE(numberOf(std::string("inf")));
        CHECK_FALSE(numberOf(std::numeric_limits<double>::infinity()));
        CHECK_FALSE(numberOf(std::numeric_limits<double>::quiet_NaN()));
        CHECK_FALSE(numberOf(true));
        CHECK_FALSE(numberProp(PrimitiveNode{}, "n"));
    }
}
