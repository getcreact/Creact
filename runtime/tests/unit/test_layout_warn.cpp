#include "layout/yoga/layout_warn.h"

#include <doctest/doctest.h>

#include <string>

namespace creact::test {
    TEST_CASE("layout warnings: each id warns once until the warnings are reset") {
        creact::resetLayoutWarnings();
        CHECK(creact::layoutWarningCount() == 0);

        creact::warnLayoutOnce("display-grid", "first");
        creact::warnLayoutOnce("display-grid", "again");
        CHECK(creact::layoutWarningCount() == 1);

        const std::string built = std::string("length:") + "12qx";
        creact::warnLayoutOnce(built, "a built id");
        creact::warnLayoutOnce("length:12qx", "the same id as a literal");
        CHECK(creact::layoutWarningCount() == 2);

        creact::resetLayoutWarnings();
        CHECK(creact::layoutWarningCount() == 0);

        creact::warnLayoutOnce("display-grid", "after reset");
        CHECK(creact::layoutWarningCount() == 1);
        creact::resetLayoutWarnings();
    }
}
