#ifndef CREACT_TESTS_UNIT_AUTO_MIN_SIZE_FIXTURE_H
#define CREACT_TESTS_UNIT_AUTO_MIN_SIZE_FIXTURE_H

#include "layout_fixture.h"

#include "layout/yoga/auto_min_size.h"

#include <string>

namespace creact::test {
    inline void settleWithAutoMin(LayoutTree &f) {
        f.settle();
        for (int pass = 0; pass < 4 && creact::applyAutoMinSizes(f.root); ++pass) f.settle();
    }

    inline creact::PrimitiveNode *rowOf(LayoutTree &f, float width) {
        return f.add(f.root, R"({"display":"flex","height":40,"width":)" + std::to_string(width) + "}");
    }

    inline creact::PrimitiveNode *itemWithWideChild(LayoutTree &f, creact::PrimitiveNode *row,
                                                    const std::string &itemProps = "{}") {
        creact::PrimitiveNode *item = f.add(row, itemProps);
        f.add(item, R"({"width":300,"height":10})");

        return item;
    }
}

#endif
