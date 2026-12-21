#ifndef CREACT_LAYOUT_IMAGE_LOADS_H
#define CREACT_LAYOUT_IMAGE_LOADS_H

#include "render/image_decode.h"

#include <cstddef>
#include <cstdint>
#include <deque>
#include <functional>
#include <string>
#include <unordered_map>
#include <vector>

namespace creact {
    class IAssetSource;
    class Layout;
    struct PrimitiveNode;

    class ImageLoads {
    public:
        using Dispatch = std::function<void(uint32_t handle, const std::string &json)>;

        void track(PrimitiveNode *node);

        void forget(PrimitiveNode *node);

        void update(const IAssetSource *assets, Layout &layout);

        void reload(const std::string &asset);

        void dispatch(const Dispatch &send);

        bool hasPending() const { return !pending_.empty(); }

        size_t trackedCount() const { return entries_.size(); }

    private:
        struct Entry {
            PrimitiveNode *node = nullptr;
            std::string source;
            bool probed = false;
            bool stale = false;
        };

        struct Pending {
            uint32_t handle = 0;
            std::string json;
        };

        enum class Probe { None, Stale, SourceChanged };

        static Probe probeNeeded(const Entry &e);

        void switchSource(Entry &e);

        void eraseEntry(size_t index);

        ImageSize probe(Entry &e, const IAssetSource *assets);

        ImageSize sizeOf(const IAssetSource *assets, const std::string &asset);

        void retainSource(const std::string &asset);

        void releaseSource(const std::string &asset);

        void queueLoadEvent(uint32_t handle, ImageSize size);

        void dropPending(uint32_t handle);

        std::vector<Entry> entries_;
        std::unordered_map<const PrimitiveNode *, size_t> entryIndex_;
        std::unordered_map<std::string, size_t> sourceUsers_;
        std::unordered_map<std::string, ImageSize> sizes_;
        std::deque<Pending> pending_;
    };
}

#endif
