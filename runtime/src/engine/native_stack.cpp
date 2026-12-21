#include "engine/native_stack.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <intrin.h>
#elif defined(__APPLE__) || defined(__linux__)
#include <pthread.h>
#endif

namespace creact {
    namespace {
        constexpr uintptr_t kNativeReserveBytes = 256 * 1024;

        uintptr_t approximateStackPointer() {
#if defined(_MSC_VER) && !defined(__clang__)
            return reinterpret_cast<uintptr_t>(_AddressOfReturnAddress());
#else
            return reinterpret_cast<uintptr_t>(__builtin_frame_address(0));
#endif
        }

#if defined(_WIN32)
        StackBounds queryThreadStack() {
            MEMORY_BASIC_INFORMATION region{};
            const auto here = reinterpret_cast<const void *>(approximateStackPointer());
            if (VirtualQuery(here, &region, sizeof(region)) == 0) return {};

            const auto *tib = reinterpret_cast<const NT_TIB *>(NtCurrentTeb());

            return {reinterpret_cast<uintptr_t>(region.AllocationBase), reinterpret_cast<uintptr_t>(tib->StackBase)};
        }
#elif defined(__APPLE__)
        StackBounds queryThreadStack() {
            pthread_t self = pthread_self();
            const auto high = reinterpret_cast<uintptr_t>(pthread_get_stackaddr_np(self));

            return {high - pthread_get_stacksize_np(self), high};
        }
#elif defined(__linux__)
        StackBounds queryThreadStack() {
            pthread_attr_t attr;
            if (pthread_getattr_np(pthread_self(), &attr) != 0) return {};

            void *addr = nullptr;
            size_t size = 0;
            const int rc = pthread_attr_getstack(&attr, &addr, &size);
            pthread_attr_destroy(&attr);
            if (rc != 0) return {};

            const auto low = reinterpret_cast<uintptr_t>(addr);

            return {low, low + size};
        }
#else
        StackBounds queryThreadStack() {
            return {};
        }
#endif

        uintptr_t nativeReserve(const StackBounds &bounds) {
            return std::min(kNativeReserveBytes, (bounds.high - bounds.low) / 4);
        }
    }

    size_t maxJsStackSize(const StackBounds &bounds, uintptr_t stackPointer) {
        if (!bounds.known()) return kUnknownStackBudgetBytes;

        const uintptr_t floor = bounds.low + nativeReserve(bounds);

        return stackPointer > floor ? size_t(stackPointer - floor) : 1;
    }

    void applyNativeStackLimit(::JSRuntime *rt) {
        thread_local const StackBounds bounds = queryThreadStack();
        JS_UpdateStackTop(rt);
        JS_SetMaxStackSize(rt, maxJsStackSize(bounds, approximateStackPointer()));
    }
}
