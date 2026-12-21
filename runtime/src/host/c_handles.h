#ifndef CREACT_HOST_C_HANDLES_H
#define CREACT_HOST_C_HANDLES_H

#include <cstdint>
#include <memory>
#include <mutex>
#include <unordered_map>
#include <utility>

namespace creact {
    template<typename State>
    class CHandles {
    public:
        void *open(std::shared_ptr<State> state) {
            std::lock_guard<std::mutex> lock(mu_);
            const uintptr_t key = next_++;
            states_.emplace(key, std::move(state));

            return reinterpret_cast<void *>(key);
        }

        std::shared_ptr<State> find(void *handle) const {
            std::lock_guard<std::mutex> lock(mu_);
            const auto it = states_.find(reinterpret_cast<uintptr_t>(handle));

            return it == states_.end() ? nullptr : it->second;
        }

        std::shared_ptr<State> close(void *handle) {
            std::lock_guard<std::mutex> lock(mu_);
            auto node = states_.extract(reinterpret_cast<uintptr_t>(handle));

            return node ? std::move(node.mapped()) : nullptr;
        }

        bool isOpen(void *handle) const {
            std::lock_guard<std::mutex> lock(mu_);

            return states_.contains(reinterpret_cast<uintptr_t>(handle));
        }

    private:
        mutable std::mutex mu_;
        std::unordered_map<uintptr_t, std::shared_ptr<State>> states_;
        uintptr_t next_ = 1;
    };

    template<typename State>
    class OpenHandles {
    public:
        explicit OpenHandles(CHandles<State> &handles) : handles_(handles) {}

        OpenHandles(const OpenHandles &) = delete;

        OpenHandles &operator=(const OpenHandles &) = delete;

        void *open(uint64_t id, std::shared_ptr<State> state) {
            forgetClosed();
            void *handle = handles_.open(std::move(state));
            byId_[id] = handle;

            return handle;
        }

        void *live(uint64_t id) {
            const auto it = byId_.find(id);
            if (it == byId_.end()) return nullptr;

            if (handles_.isOpen(it->second)) return it->second;

            byId_.erase(it);

            return nullptr;
        }

        void *take(uint64_t id) {
            auto node = byId_.extract(id);

            return node ? node.mapped() : nullptr;
        }

    private:
        void forgetClosed() {
            std::erase_if(byId_, [this](const auto &entry) { return !handles_.isOpen(entry.second); });
        }

        CHandles<State> &handles_;
        std::unordered_map<uint64_t, void *> byId_;
    };
}

#endif
