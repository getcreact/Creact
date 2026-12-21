#include "layout/image_loads.h"

#include "layout/layout.h"
#include "render/generated_images.h"
#include "render/primitive_node.h"

#include "creact/assets.hpp"

#include <yoga/Yoga.h>

#include <cstdio>
#include <utility>

namespace creact {
    namespace {
        std::string loadJSON(ImageSize size) {
            char buf[96];
            std::snprintf(buf, sizeof(buf), R"({"type":"load","naturalWidth":%u,"naturalHeight":%u})",
                          static_cast<unsigned>(size.width), static_cast<unsigned>(size.height));

            return buf;
        }

        bool setNatural(PrimitiveNode &node, ImageSize size) {
            const auto w = static_cast<float>(size.width);
            const auto h = static_cast<float>(size.height);
            const MediaState::ImageNatural &natural = node.media().image;
            if (natural.width == w && natural.height == h) return false;

            node.editMedia().image = {w, h};
            if (node.yoga && YGNodeHasMeasureFunc(node.yoga)) YGNodeMarkDirty(node.yoga);

            return true;
        }
    }

    void ImageLoads::track(PrimitiveNode *node) {
        if (!node || node->type != PrimitiveType::Image) return;

        if (!entryIndex_.try_emplace(node, entries_.size()).second) return;

        entries_.push_back(Entry{.node = node});
    }

    void ImageLoads::forget(PrimitiveNode *node) {
        if (!node || node->type != PrimitiveType::Image) return;

        const auto it = entryIndex_.find(node);
        if (it == entryIndex_.end()) return;

        const size_t index = it->second;
        entryIndex_.erase(it);
        const std::string source = std::move(entries_[index].source);
        eraseEntry(index);
        dropPending(node->handle);
        releaseSource(source);
    }

    void ImageLoads::update(const IAssetSource *assets, Layout &layout) {
        bool resized = false;
        for (Entry &e: entries_) {
            const Probe need = probeNeeded(e);
            if (need == Probe::None) continue;

            if (need == Probe::SourceChanged) switchSource(e);
            const ImageSize size = probe(e, assets);
            resized = setNatural(*e.node, size) || resized;
            if (need == Probe::SourceChanged && !e.source.empty()) queueLoadEvent(e.node->handle, size);
        }

        if (resized) layout.markDirty();
    }

    void ImageLoads::reload(const std::string &asset) {
        if (asset.empty()) sizes_.clear();
        else sizes_.erase(asset);

        for (Entry &e: entries_) {
            if (asset.empty() || e.source == asset) e.stale = true;
        }
    }

    void ImageLoads::dispatch(const Dispatch &send) {
        while (!pending_.empty()) {
            Pending event = std::move(pending_.front());
            pending_.pop_front();
            send(event.handle, event.json);
        }
    }

    ImageLoads::Probe ImageLoads::probeNeeded(const Entry &e) {
        if (!e.probed || e.source != e.node->media().imageAsset) return Probe::SourceChanged;

        return e.stale ? Probe::Stale : Probe::None;
    }

    void ImageLoads::switchSource(Entry &e) {
        const std::string previous = std::exchange(e.source, e.node->media().imageAsset);
        retainSource(e.source);
        releaseSource(previous);
    }

    void ImageLoads::eraseEntry(size_t index) {
        if (index + 1 != entries_.size()) {
            entries_[index] = std::move(entries_.back());
            entryIndex_[entries_[index].node] = index;
        }

        entries_.pop_back();
    }

    ImageSize ImageLoads::probe(Entry &e, const IAssetSource *assets) {
        e.probed = true;
        e.stale = false;

        return e.source.empty() ? ImageSize{} : sizeOf(assets, e.source);
    }

    ImageSize ImageLoads::sizeOf(const IAssetSource *assets, const std::string &asset) {
        if (const auto it = sizes_.find(asset); it != sizes_.end()) return it->second;

        const ImageSize size = assets ? probeImageSize(*assets, asset) : ImageSize{};
        if (!isGeneratedImage(asset)) sizes_.emplace(asset, size);

        return size;
    }

    void ImageLoads::retainSource(const std::string &asset) {
        if (!asset.empty()) ++sourceUsers_[asset];
    }

    void ImageLoads::releaseSource(const std::string &asset) {
        const auto it = sourceUsers_.find(asset);
        if (it == sourceUsers_.end() || --it->second != 0) return;

        sourceUsers_.erase(it);
        sizes_.erase(asset);
    }

    void ImageLoads::queueLoadEvent(uint32_t handle, ImageSize size) {
        dropPending(handle);
        pending_.push_back({handle, size ? loadJSON(size) : std::string(R"({"type":"error"})")});
    }

    void ImageLoads::dropPending(uint32_t handle) {
        std::erase_if(pending_, [&](const Pending &p) { return p.handle == handle; });
    }
}
