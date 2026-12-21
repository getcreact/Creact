#include "flow_fixture.h"
#include "layout/yoga/flow.h"

#include <doctest/doctest.h>
#include <yoga/Yoga.h>

namespace creact::test {
    TEST_CASE("layout flow defaults: flex containers and items get browser defaults") {
        FlowTree t;
        PrimitiveNode *row = t.add(t.root, DisplayMode::Flex);
        CHECK(YGNodeStyleGetFlexDirection(row->yoga) == YGFlexDirectionRow);
        CHECK(YGNodeStyleGetFlexWrap(row->yoga) == YGWrapNoWrap);
        CHECK(YGNodeStyleGetAlignItems(row->yoga) == YGAlignStretch);

        PrimitiveNode *item = t.add(row, DisplayMode::Block);
        CHECK(YGNodeStyleGetFlexGrow(item->yoga) == doctest::Approx(0.0f));
        CHECK(YGNodeStyleGetFlexShrink(item->yoga) == doctest::Approx(1.0f));
        CHECK(YGNodeStyleGetFlexBasis(item->yoga).unit == YGUnitAuto);

        item->layoutSpec.flex = 2.0f;
        resolveItem(item);
        CHECK(YGNodeStyleGetFlexGrow(item->yoga) == doctest::Approx(2.0f));
        CHECK(YGNodeStyleGetFlexBasis(item->yoga).unit == YGUnitPercent);
        CHECK(YGNodeStyleGetFlexBasis(item->yoga).value == doctest::Approx(0.0f));

        PrimitiveNode *stacked = t.add(t.root, DisplayMode::Block);
        CHECK(YGNodeStyleGetFlexShrink(stacked->yoga) == doctest::Approx(0.0f));
    }

    TEST_CASE("layout flow defaults: align-content moves a block's content as one and distributed values fall back") {
        FlowTree t;
        PrimitiveNode *box = t.add(t.root, DisplayMode::Block);
        t.add(box, DisplayMode::Block);

        box->layoutSpec.alignContent = AlignMode::End;
        resolveContainer(box);
        CHECK(YGNodeStyleGetJustifyContent(box->yoga) == YGJustifyFlexEnd);

        box->layoutSpec.alignContent = AlignMode::SpaceAround;
        resolveContainer(box);
        CHECK(YGNodeStyleGetJustifyContent(box->yoga) == YGJustifyCenter);

        box->layoutSpec.alignContent = AlignMode::SpaceBetween;
        resolveContainer(box);
        CHECK(YGNodeStyleGetJustifyContent(box->yoga) == YGJustifyFlexStart);
    }
}
