#include "layout_fixture.h"

#include <doctest/doctest.h>

namespace creact::test {
    TEST_CASE("apply props: every JSON string escape is decoded") {
        LayoutTree t;
        const PrimitiveNode *text = t.add(t.root, R"({"text":"a\"b\\c\/d\ne\tf\rg\bh\fi é"})", PrimitiveType::Text);

        CHECK(text->paint.textValue == "a\"b\\c/d\ne\tf\rg\bh\fi \xC3\xA9");
    }

    TEST_CASE("apply props: a number may start with its decimal point") {
        LayoutTree t;
        const PrimitiveNode *box = t.add(t.root, R"({"opacity":.25})");

        CHECK(box->paint.opacity == doctest::Approx(0.25f));
    }
}
