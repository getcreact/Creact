#ifndef CREACT_TESTS_UNIT_ALLOCATION_COUNTER_H
#define CREACT_TESTS_UNIT_ALLOCATION_COUNTER_H

#include <cstddef>

namespace creact::test {
    long long liveAllocations();

    std::size_t bytesAllocatedOnThisThread();
}

#endif
