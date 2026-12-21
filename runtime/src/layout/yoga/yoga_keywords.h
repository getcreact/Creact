#ifndef CREACT_LAYOUT_YOGA_YOGA_KEYWORDS_H
#define CREACT_LAYOUT_YOGA_YOGA_KEYWORDS_H

#include "render/primitive_node.h"

#include <yoga/Yoga.h>

#include <string_view>

namespace creact {
    AlignMode alignKeyword(std::string_view s);

    JustifyMode justifyKeyword(std::string_view s);

    AlignMode justifySelfKeyword(std::string_view s);

    FlexDirectionMode flexDirectionKeyword(std::string_view s);

    FlexWrapMode flexWrapKeyword(std::string_view s);

    YGFlexDirection yogaFlexDirection(FlexDirectionMode mode, YGFlexDirection fallback);

    YGWrap yogaWrap(FlexWrapMode mode, YGWrap fallback);

    YGJustify yogaJustify(JustifyMode mode, YGJustify fallback);

    YGAlign yogaAlign(AlignMode mode, YGAlign fallback);

    OverflowMode parseOverflow(std::string_view s);
}

#endif
