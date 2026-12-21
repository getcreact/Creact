#include <doctest/doctest.h>

#include "text_field_fixture.h"

#include <string>

namespace creact::test {
    using namespace creact::text_edit;

    TEST_CASE("max length: typing stops at the limit, a number or a string") {
        TextField f;
        f.n.props.set("maxLength", 3.0);
        f.typeEach("abcdef");
        CHECK(f.value() == "abc");

        TextField s;
        s.n.props.set("maxLength", std::string("2"));
        s.typeEach("xyz");
        CHECK(s.value() == "xy");

        TextField bad;
        bad.n.props.set("maxLength", std::string("lots"));
        bad.typeEach("xyz");
        CHECK(bad.value() == "xyz");
    }

    TEST_CASE("max length: paste and IME commits are cut to fit, a selection makes room") {
        TextField f("ab");
        f.n.props.set("maxLength", 5.0);
        f.editor().paste("123456");
        CHECK(f.value() == "ab123");
        CHECK(f.focus() == 5);

        f.select(0, 2);
        f.editor().type("WXYZ", true);
        CHECK(f.value() == "WX123");
    }

    TEST_CASE("max length: counts UTF-16 code units and never splits a surrogate pair") {
        TextField f("a");
        f.n.props.set("maxLength", 2.0);
        f.editor().paste(kGrin);
        CHECK(f.value() == "a");
        f.n.props.set("maxLength", 3.0);
        f.editor().paste(kGrin + kGrin);
        CHECK(f.value() == "a" + kGrin);
    }

    TEST_CASE("max length: a value over the limit from the app stays, and edits that don't grow it still work") {
        TextField f;
        f.n.props.set("maxLength", 3.0);
        f.setValueFromApp("abcdef");
        f.select(6, 6);
        CHECK(f.value() == "abcdef");
        f.typeEach("g");
        CHECK(f.value() == "abcdef");
        f.key("Backspace");
        CHECK(f.value() == "abcde");
        f.select(0, 2);
        f.typeEach("Z");
        CHECK(f.value() == "Zcde");
        f.select(0, 1);
        f.editor().paste("123");
        CHECK(f.value() == "1cde");
    }
}
