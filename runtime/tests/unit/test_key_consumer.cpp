#include "key_consumer.h"

#include <doctest/doctest.h>

namespace creact::test {
    TEST_CASE("key consumer: paint and layout keys name the subsystem that applies them") {
        for (const char *key: {"backgroundColor", "borderWidth", "opacity", "color"}) {
            INFO(key);
            CHECK(nativeConsumerOf(key) == KeyConsumer::Paint);
        }
        for (const char *key: {"width", "flexDirection", "display", "position", "overflowX", "contain", "flexFlow"}) {
            INFO(key);
            CHECK(nativeConsumerOf(key) == KeyConsumer::Layout);
        }
    }

    TEST_CASE("key consumer: both spellings of the class prop belong to the class list") {
        CHECK(nativeConsumerOf("className") == KeyConsumer::ClassList);
        CHECK(nativeConsumerOf("class") == KeyConsumer::ClassList);
    }

    TEST_CASE("key consumer: every transition and animation key belongs to the motion spec") {
        for (const char *key:
             {"transition", "transitionProperty", "transitionDuration", "transitionTimingFunction", "transitionDelay",
              "animation", "animationName", "animationDuration", "animationTimingFunction", "animationDelay",
              "animationIterationCount", "animationDirection", "animationFillMode", "animationPlayState"}) {
            INFO(key);
            CHECK(nativeConsumerOf(key) == KeyConsumer::MotionSpec);
        }
    }

    TEST_CASE("key consumer: props the runtime reads off the node by name are node attributes") {
        for (const char *key:
             {"role", "disabled", "readOnly", "type", "maxLength", "wrap", "fieldSizing", "tabIndex", "href",
              "__crTopLayer", "__crModal"}) {
            INFO(key);
            CHECK(nativeConsumerOf(key) == KeyConsumer::NodeAttribute);
        }
    }

    TEST_CASE("key consumer: keys nothing native reads have no consumer") {
        for (const char *key:
             {"", "notAStyleKey", "Width", "classname", "id", "testID", "name", "selected", "checked", "__crUnknown"}) {
            INFO(key);
            CHECK(nativeConsumerOf(key) == KeyConsumer::None);
        }
    }
}
