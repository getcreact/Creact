#ifndef CREACT_RENDER_GIF_GIF_ANIMATIONS_H
#define CREACT_RENDER_GIF_GIF_ANIMATIONS_H

#include "render/gif/gif_decoder.h"
#include "render/gif/gif_timeline.h"
#include "render/primitive_node.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace creact {
    class IAssetSource;

    constexpr size_t kMaxGifCatchUpFrames = 8;

    bool drawsImageAsset(PrimitiveType type);

    class GifAnimations {
    public:
        using InvalidateTexture = std::function<void(const std::string &)>;

        GifAnimations() = default;

        ~GifAnimations();

        GifAnimations(const GifAnimations &) = delete;

        GifAnimations &operator=(const GifAnimations &) = delete;

        void track(PrimitiveNode *node);

        void forget(PrimitiveNode *node);

        bool update(double nowMs, const IAssetSource *assets, const InvalidateTexture &invalidate);

        void reload(const std::string &source);

        float secondsUntilNextFrame(double nowMs) const;

        size_t trackedCount() const { return entries_.size(); }

        size_t clipCount() const { return clips_.size(); }

        size_t framesShown() const { return framesShown_; }

        size_t framesComposited() const;

    private:
        struct Clip {
            std::string source;
            std::string asset;
            GifDecoder decoder;
            GifTimeline timeline;
            double startMs = 0.0;
            double nextMs = 0.0;
            std::optional<size_t> shown;
            uint32_t shownLoop = 0;
            size_t users = 0;
            bool visible = false;
            bool published = false;
        };

        struct Entry {
            PrimitiveNode *node = nullptr;
            std::string source;
            Clip *clip = nullptr;
        };

        void rebind(Entry &e, double nowMs, const IAssetSource *assets);

        Clip *acquire(const std::string &source, double nowMs, const IAssetSource *assets);

        void release(Clip *clip);

        bool advance(Clip &clip, double nowMs, const InvalidateTexture &invalidate);

        bool fellBehind(const Clip &clip, const GifTimelineStop &stop) const;

        GifTimelineStop resumeAfterShown(Clip &clip, double nowMs) const;

        void show(Clip &clip, size_t frame, const InvalidateTexture &invalidate);

        void markVisibility();

        bool assignFrames();

        void flushReleased(const InvalidateTexture &invalidate);

        std::vector<Entry> entries_;
        std::vector<std::unique_ptr<Clip>> clips_;
        std::vector<std::string> released_;
        size_t framesShown_ = 0;
    };
}

#endif
