#include "diagnostics/bench_probes.h"

#include <quickjs.h>

#include <algorithm>
#include <vector>

namespace creact::bench {
    namespace {
        std::vector<::JSRuntime *> &liveRuntimes() {
            static std::vector<::JSRuntime *> runtimes;

            return runtimes;
        }

        void addUsage(JsHeap &heap, const JSMemoryUsage &usage) {
            heap.mallocBytes += usage.malloc_size;
            heap.usedBytes += usage.memory_used_size;
            heap.objects += usage.obj_count;
        }
    }

    void trackJsRuntime(::JSRuntime *rt) {
        if (rt) liveRuntimes().push_back(rt);
    }

    void untrackJsRuntime(::JSRuntime *rt) {
        auto &runtimes = liveRuntimes();
        runtimes.erase(std::remove(runtimes.begin(), runtimes.end(), rt), runtimes.end());
    }

    JsHeap jsHeap() {
        JsHeap heap;
        for (::JSRuntime *rt: liveRuntimes()) {
            JSMemoryUsage usage{};
            JS_ComputeMemoryUsage(rt, &usage);
            addUsage(heap, usage);
        }

        return heap;
    }
}
