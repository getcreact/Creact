#include "layout/yoga/display_mode.h"
#include "layout/yoga/flow.h"
#include "layout/yoga/layout_warn.h"

#include <doctest/doctest.h>

namespace creact::test {
    TEST_CASE("layout keywords: display keywords are matched case-insensitively and unknown ones fall back to block") {
        CHECK(parseDisplayMode("block") == DisplayMode::Block);
        CHECK(parseDisplayMode("flow-root") == DisplayMode::Block);
        CHECK(parseDisplayMode("-webkit-box") == DisplayMode::Block);
        CHECK(parseDisplayMode("inline") == DisplayMode::Inline);
        CHECK(parseDisplayMode("Inline-Block") == DisplayMode::InlineBlock);
        CHECK(parseDisplayMode(" flex ") == DisplayMode::Flex);
        CHECK(parseDisplayMode("inline-flex") == DisplayMode::InlineFlex);
        CHECK(parseDisplayMode("GRID") == DisplayMode::Grid);
        CHECK(parseDisplayMode("contents") == DisplayMode::Contents);
        CHECK(parseDisplayMode("none") == DisplayMode::None);

        resetLayoutWarnings();
        CHECK(parseDisplayMode("table-cell") == DisplayMode::Block);
        CHECK(layoutWarningCount() == 1);
        parseDisplayMode("table-cell");
        CHECK(layoutWarningCount() == 1);
        resetLayoutWarnings();
    }

    TEST_CASE("layout keywords: position keywords match case-insensitively and anything else is static") {
        CHECK(parsePositionMode("relative") == PositionMode::Relative);
        CHECK(parsePositionMode("ABSOLUTE") == PositionMode::Absolute);
        CHECK(parsePositionMode("fixed") == PositionMode::Fixed);
        CHECK(parsePositionMode("-webkit-sticky") == PositionMode::Sticky);
        CHECK(parsePositionMode("static") == PositionMode::Static);
        CHECK(parsePositionMode("bogus") == PositionMode::Static);
        CHECK(isOutOfFlow(PositionMode::Absolute));
        CHECK(isOutOfFlow(PositionMode::Fixed));
        CHECK_FALSE(isOutOfFlow(PositionMode::Sticky));
    }
}
