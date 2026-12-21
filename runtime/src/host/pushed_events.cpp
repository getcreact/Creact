#include "host/pushed_events.h"

#include "engine/js_runtime.h"

namespace creact {
    bool PushedEvents::push(std::string_view json) {
        std::lock_guard<std::mutex> lock(mu_);
        const bool firstWaiting = queued_.empty();
        queued_.emplace_back(json);

        return firstWaiting;
    }

    bool PushedEvents::empty() const {
        std::lock_guard<std::mutex> lock(mu_);

        return queued_.empty();
    }

    void PushedEvents::deliverTo(JSRuntime &runtime) {
        std::vector<std::string> batch;
        {
            std::lock_guard<std::mutex> lock(mu_);
            batch.swap(queued_);
        }

        for (const std::string &json: batch) runtime.pushEvent(json);
    }
}
