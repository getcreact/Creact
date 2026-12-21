#ifndef CREACT_HOST_ROUTER_SLOT_H
#define CREACT_HOST_ROUTER_SLOT_H

#include "creact/creact.hpp"

#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace creact {
    class RouterSlot final : public IBridgeRouter {
    public:
        explicit RouterSlot(IBridgeRouter *borrowed) : target_(borrowed) {}

        void adopt(std::unique_ptr<IBridgeRouter> router) {
            if (owned_) retired_.push_back(std::move(owned_));

            target_ = router.get();
            owned_ = std::move(router);
            if (callDepth_ == 0) retired_.clear();
        }

        void onDispatch(std::string_view json) override {
            const CallScope scope(*this);
            if (target_) target_->onDispatch(json);
        }

        void onQuery(std::string name, std::string payload, std::function<void(bool, std::string)> done) override {
            const CallScope scope(*this);
            if (target_) {
                target_->onQuery(std::move(name), std::move(payload), std::move(done));

                return;
            }

            if (done) done(false, "no router configured");
        }

    private:
        class CallScope {
        public:
            explicit CallScope(RouterSlot &slot) : slot_(slot) { ++slot_.callDepth_; }

            ~CallScope() {
                if (--slot_.callDepth_ == 0) slot_.retired_.clear();
            }

            CallScope(const CallScope &) = delete;

            CallScope &operator=(const CallScope &) = delete;

        private:
            RouterSlot &slot_;
        };

        IBridgeRouter *target_;
        std::unique_ptr<IBridgeRouter> owned_;
        std::vector<std::unique_ptr<IBridgeRouter>> retired_;
        int callDepth_ = 0;
    };
}

#endif
