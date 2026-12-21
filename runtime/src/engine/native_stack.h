#ifndef CREACT_ENGINE_NATIVE_STACK_H
#define CREACT_ENGINE_NATIVE_STACK_H

#include <quickjs.h>

#include <cstddef>
#include <cstdint>

namespace creact {
    struct StackBounds {
        uintptr_t low = 0;
        uintptr_t high = 0;

        bool known() const { return high > low; }
    };

    inline constexpr size_t kUnknownStackBudgetBytes = 256 * 1024;

    size_t maxJsStackSize(const StackBounds &bounds, uintptr_t stackPointer);

    void applyNativeStackLimit(::JSRuntime *rt);
}

#endif
