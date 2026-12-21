#include "allocation_counter.h"

#include <atomic>
#include <cstddef>
#include <cstdlib>
#include <new>

namespace {
    std::atomic<long long> g_liveAllocations{0};
    thread_local std::size_t t_bytesOnThisThread = 0;

    void countAllocation(std::size_t bytes) {
        g_liveAllocations.fetch_add(1, std::memory_order_relaxed);
        t_bytesOnThisThread += bytes;
    }
}

namespace creact::test {
    long long liveAllocations() {
        return g_liveAllocations.load(std::memory_order_relaxed);
    }

    std::size_t bytesAllocatedOnThisThread() {
        return t_bytesOnThisThread;
    }
}

void *operator new(std::size_t n) {
    if (n == 0) n = 1;

    void *p = std::malloc(n);
    if (!p) throw std::bad_alloc();

    countAllocation(n);

    return p;
}

void *operator new[](std::size_t n) {
    return ::operator new(n);
}

void *operator new(std::size_t n, const std::nothrow_t &) noexcept {
    if (n == 0) n = 1;

    void *p = std::malloc(n);
    if (p) countAllocation(n);

    return p;
}

void *operator new[](std::size_t n, const std::nothrow_t &tag) noexcept {
    return ::operator new(n, tag);
}

void operator delete(void *p) noexcept {
    if (!p) return;

    g_liveAllocations.fetch_sub(1, std::memory_order_relaxed);
    std::free(p);
}

void operator delete[](void *p) noexcept {
    ::operator delete(p);
}
void operator delete(void *p, std::size_t) noexcept {
    ::operator delete(p);
}
void operator delete[](void *p, std::size_t) noexcept {
    ::operator delete(p);
}
void operator delete(void *p, const std::nothrow_t &) noexcept {
    ::operator delete(p);
}
void operator delete[](void *p, const std::nothrow_t &) noexcept {
    ::operator delete(p);
}
