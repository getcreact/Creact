#ifndef CREACT_TESTS_UNIT_KEY_CONSUMER_H
#define CREACT_TESTS_UNIT_KEY_CONSUMER_H

#include <string>

namespace creact::test {
    enum class KeyConsumer {
        None,
        Paint,
        Layout,
        ClassList,
        MotionSpec,
        NodeAttribute,
    };

    KeyConsumer nativeConsumerOf(const std::string &key);
}

#endif
