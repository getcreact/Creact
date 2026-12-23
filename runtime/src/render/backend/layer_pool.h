#ifndef CREACT_RENDER_BACKEND_LAYER_POOL_H
#define CREACT_RENDER_BACKEND_LAYER_POOL_H

#include <cstddef>
#include <cstdint>
#include <vector>

namespace creact {
    template<class Target>
    class LayerPool {
    public:
        static constexpr uint32_t kIdleFrames = 120;

        template<class Create>
        Target acquire(int width, int height, Create &&create) {
            if (width <= 0 || height <= 0) return Target{};

            for (Entry &entry: entries_) {
                if (entry.busy || entry.width != width || entry.height != height) continue;

                entry.busy = true;
                entry.lastUsed = frame_;

                return entry.target;
            }

            Target target = createFailed_ ? Target{} : create(width, height);
            if (!target) {
                createFailed_ = true;

                return Target{};
            }

            entries_.push_back(Entry{target, width, height, frame_, true});

            return target;
        }

        void release(const Target &target) {
            for (Entry &entry: entries_) {
                if (entry.busy && entry.target == target) {
                    entry.busy = false;

                    return;
                }
            }
        }

        template<class Destroy>
        void endFrame(Destroy &&destroy) {
            ++frame_;
            size_t kept = 0;
            for (Entry &entry: entries_) {
                entry.busy = false;
                if (frame_ - entry.lastUsed > kIdleFrames) {
                    destroy(entry.target, entry.width, entry.height);
                    continue;
                }

                entries_[kept++] = entry;
            }

            entries_.resize(kept);
        }

        template<class Destroy>
        size_t dropFree(Destroy &&destroy) {
            size_t kept = 0;
            size_t dropped = 0;
            for (Entry &entry: entries_) {
                if (!entry.busy) {
                    destroy(entry.target, entry.width, entry.height);
                    ++dropped;
                    continue;
                }

                entries_[kept++] = entry;
            }

            entries_.resize(kept);

            return dropped;
        }

        template<class Destroy>
        void clear(Destroy &&destroy) {
            for (Entry &entry: entries_) destroy(entry.target, entry.width, entry.height);
            forget();
        }

        void forget() {
            entries_.clear();
            frame_ = 0;
            createFailed_ = false;
        }

        size_t size() const { return entries_.size(); }

        size_t busy() const {
            size_t count = 0;
            for (const Entry &entry: entries_) count += entry.busy ? 1 : 0;

            return count;
        }

        int64_t pixels() const {
            int64_t total = 0;
            for (const Entry &entry: entries_) total += int64_t(entry.width) * entry.height;

            return total;
        }

    private:
        struct Entry {
            Target target{};
            int width = 0;
            int height = 0;
            uint64_t lastUsed = 0;
            bool busy = false;
        };

        std::vector<Entry> entries_;
        uint64_t frame_ = 0;
        bool createFailed_ = false;
    };
}

#endif
