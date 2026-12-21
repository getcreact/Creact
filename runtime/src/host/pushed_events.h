#ifndef CREACT_HOST_PUSHED_EVENTS_H
#define CREACT_HOST_PUSHED_EVENTS_H

#include <mutex>
#include <string>
#include <string_view>
#include <vector>

namespace creact {
    class JSRuntime;

    class PushedEvents {
    public:
        bool push(std::string_view json);

        bool empty() const;

        void deliverTo(JSRuntime &runtime);

    private:
        mutable std::mutex mu_;
        std::vector<std::string> queued_;
    };
}

#endif
