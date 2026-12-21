#ifndef CREACT_TESTS_UNIT_SCROLLER_BUILDERS_H
#define CREACT_TESTS_UNIT_SCROLLER_BUILDERS_H

#include "layout_fixture.h"

#include <vector>

namespace creact::test {
    inline constexpr const char *kScroller = R"({"width":200,"height":100,"overflow":"scroll"})";
    inline constexpr const char *kRowScroller =
        R"({"width":200,"height":100,"display":"flex","flexDirection":"row","overflow":"scroll"})";
    inline constexpr const char *kRow = R"({"height":50,"flexShrink":0})";
    inline constexpr const char *kColumn = R"({"width":150,"height":50,"flexShrink":0})";

    inline std::vector<creact::PrimitiveNode *> addChildren(LayoutTree &t, creact::PrimitiveNode *parent,
                                                            const char *json, int count) {
        std::vector<creact::PrimitiveNode *> out;
        for (int i = 0; i < count; ++i) out.push_back(t.add(parent, json));

        return out;
    }
}

#endif
