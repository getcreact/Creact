#include "key_consumer.h"

#include "layout/animation/motion_specs.h"
#include "layout/paint/paint_key.h"
#include "layout/yoga/style_to_yoga.h"

#include <algorithm>
#include <span>
#include <string_view>

namespace creact::test {
    namespace {
        constexpr std::string_view kClassListKeys[] = {"className", "class"};

        constexpr std::string_view kNodeAttributeKeys[] = {
            "role",        "disabled", "readOnly", "type",         "maxLength", "wrap",
            "fieldSizing", "tabIndex", "href",     "__crTopLayer", "__crModal",
        };

        bool contains(std::span<const std::string_view> keys, std::string_view key) {
            return std::ranges::find(keys, key) != keys.end();
        }
    }

    KeyConsumer nativeConsumerOf(const std::string &key) {
        if (creact::isPaintKey(key)) return KeyConsumer::Paint;

        if (creact::isStyleKey(key)) return KeyConsumer::Layout;

        if (contains(kClassListKeys, key)) return KeyConsumer::ClassList;

        if (creact::isMotionSpecKey(key)) return KeyConsumer::MotionSpec;

        if (contains(kNodeAttributeKeys, key)) return KeyConsumer::NodeAttribute;

        return KeyConsumer::None;
    }
}
