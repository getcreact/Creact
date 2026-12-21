#include "layout/animation/motion_specs.h"
#include "render/style/animator.h"

#include <doctest/doctest.h>

#include <string>

namespace creact::test {
    namespace {
        struct MotionNode {
            PrimitiveNode node;

            bool refresh() { return refreshMotionSpecs(&node, nullptr); }
        };
    }

    TEST_CASE("motion specs: the spec keys are exactly the transition and animation properties") {
        for (const char *key:
             {"transition", "transitionProperty", "transitionDuration", "transitionTimingFunction", "transitionDelay",
              "animation", "animationName", "animationDuration", "animationTimingFunction", "animationDelay",
              "animationIterationCount", "animationDirection", "animationFillMode", "animationPlayState"}) {
            INFO(key);
            CHECK(isMotionSpecKey(key));
        }
        for (const char *key: {"", "transform", "transitionBehavior", "Transition", "starting:opacity"}) {
            INFO(key);
            CHECK_FALSE(isMotionSpecKey(key));
        }
    }

    TEST_CASE("motion specs: a node without motion props gets no animator") {
        MotionNode m;
        m.node.props.set("opacity", 0.5);

        CHECK_FALSE(m.refresh());
        CHECK(m.node.animator == nullptr);
    }

    TEST_CASE("motion specs: transition specs compose once and recompose without reporting an animation change") {
        MotionNode m;
        m.node.props.set("transition", std::string("opacity 100ms linear"));

        CHECK_FALSE(m.refresh());
        REQUIRE(m.node.animator != nullptr);
        REQUIRE(m.node.animator->transitionSpecs.size() == 1);
        CHECK(m.node.animator->transitionSpecs[0].durationMs == doctest::Approx(100));
        CHECK(m.node.animator->animationSpecs.empty());

        CHECK_FALSE(m.refresh());

        m.node.props.set("transitionDuration", std::string("50ms"));
        CHECK_FALSE(m.refresh());
        CHECK(m.node.animator->transitionSpecs[0].durationMs == doctest::Approx(50));
    }

    TEST_CASE("motion specs: animation specs recompose only when an animation prop changes") {
        MotionNode m;
        m.node.props.set("animationName", std::string("fade"));
        m.node.props.set("animationDuration", std::string("200ms"));

        CHECK(m.refresh());
        REQUIRE(m.node.animator->animationSpecs.size() == 1);
        CHECK(m.node.animator->animationSpecs[0].name == "fade");
        CHECK_FALSE(m.refresh());

        m.node.props.set("animationDuration", std::string("300ms"));
        CHECK(m.refresh());
        CHECK(m.node.animator->animationSpecs[0].durationMs == doctest::Approx(300));

        m.node.props.erase("animationName");
        CHECK(m.refresh());
        CHECK(m.node.animator->animationSpecs.empty());
    }
}
