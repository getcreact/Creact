#include "layout/yoga/display_mode.h"

#include "layout/yoga/layout_warn.h"
#include "render/style/css_parts.h"

#include <optional>
#include <string>

namespace creact {
    namespace {
        constexpr CssKeyword<DisplayMode> kDisplayNames[] = {
            {"block", DisplayMode::Block},
            {"flow", DisplayMode::Block},
            {"flow-root", DisplayMode::Block},
            {"list-item", DisplayMode::Block},
            {"box", DisplayMode::Block},
            {"-webkit-box", DisplayMode::Block},
            {"inline", DisplayMode::Inline},
            {"inline-block", DisplayMode::InlineBlock},
            {"inline-flow-root", DisplayMode::InlineBlock},
            {"inline-box", DisplayMode::InlineBlock},
            {"-webkit-inline-box", DisplayMode::InlineBlock},
            {"flex", DisplayMode::Flex},
            {"inline-flex", DisplayMode::InlineFlex},
            {"grid", DisplayMode::Grid},
            {"inline-grid", DisplayMode::InlineGrid},
            {"contents", DisplayMode::Contents},
            {"none", DisplayMode::None},
        };

        constexpr CssKeyword<PositionMode> kPositionNames[] = {
            {"relative", PositionMode::Relative},     {"absolute", PositionMode::Absolute},
            {"fixed", PositionMode::Fixed},           {"sticky", PositionMode::Sticky},
            {"-webkit-sticky", PositionMode::Sticky},
        };

        void warnUnsupportedDisplay(std::string_view s) {
            const std::string value(s);
            const std::string message = "display: \"" + value + "\" is not supported, laid out as display: block";
            warnLayoutOnce("display:" + value, message.c_str());
        }
    }

    DisplayMode parseDisplayMode(std::string_view s) {
        if (const std::optional<DisplayMode> mode = cssKeyword<DisplayMode>(s, kDisplayNames)) return *mode;

        warnUnsupportedDisplay(s);

        return DisplayMode::Block;
    }

    PositionMode parsePositionMode(std::string_view s) {
        return cssKeyword<PositionMode>(s, kPositionNames).value_or(PositionMode::Static);
    }

    bool isInlineLevel(DisplayMode d) {
        return d == DisplayMode::Inline || d == DisplayMode::InlineBlock || d == DisplayMode::InlineFlex ||
               d == DisplayMode::InlineGrid;
    }

    bool isBlockFlow(DisplayMode d) {
        return d == DisplayMode::Block || d == DisplayMode::InlineBlock;
    }

    bool isGrid(DisplayMode d) {
        return d == DisplayMode::Grid || d == DisplayMode::InlineGrid;
    }

    bool isFlexContainer(DisplayMode d) {
        return d == DisplayMode::Flex || d == DisplayMode::InlineFlex;
    }

    bool isOutOfFlow(PositionMode p) {
        return p == PositionMode::Absolute || p == PositionMode::Fixed;
    }

    bool isInFlow(const PrimitiveNode *n) {
        return n->layoutSpec.display != DisplayMode::None && !isOutOfFlow(n->layoutSpec.position);
    }
}
