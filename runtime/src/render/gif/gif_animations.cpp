#include "render/gif/gif_animations.h"

#include "creact/assets.hpp"
#include "render/generated_images.h"

#include <algorithm>
#include <limits>
#include <utility>

namespace creact {
    namespace {
        constexpr double kNever = std::numeric_limits<double>::infinity();

        bool hasArea(const PrimitiveNode &n) {
            return n.layout.w > 0.0f && n.layout.h > 0.0f;
        }

        size_t forwardDistance(size_t from, size_t to, size_t count) {
            return to >= from ? to - from : count - from + to;
        }
    }

    bool drawsImageAsset(PrimitiveType type) {
        return type == PrimitiveType::Image || type == PrimitiveType::NineSlice || type == PrimitiveType::Sprite;
    }

    GifAnimations::~GifAnimations() {
        for (const auto &clip: clips_) {
            if (clip->published) releaseGeneratedImage(clip->asset);
        }
    }

    void GifAnimations::track(PrimitiveNode *node) {
        if (!node || !drawsImageAsset(node->type)) return;

        for (const Entry &e: entries_) {
            if (e.node == node) return;
        }

        Entry e;
        e.node = node;
        entries_.push_back(std::move(e));
    }

    void GifAnimations::forget(PrimitiveNode *node) {
        auto it = std::find_if(entries_.begin(), entries_.end(), [&](const Entry &e) { return e.node == node; });
        if (it == entries_.end()) return;

        Clip *clip = it->clip;
        if (node->hasMedia()) node->editMedia().gif.asset.clear();
        entries_.erase(it);
        if (clip) release(clip);
    }

    bool GifAnimations::update(double nowMs, const IAssetSource *assets, const InvalidateTexture &invalidate) {
        flushReleased(invalidate);
        for (Entry &e: entries_) {
            if (e.source != e.node->media().imageAsset) rebind(e, nowMs, assets);
        }

        markVisibility();
        bool advanced = false;
        for (const auto &clip: clips_) advanced = advance(*clip, nowMs, invalidate) || advanced;
        const bool reassigned = assignFrames();
        flushReleased(invalidate);

        return advanced || reassigned;
    }

    void GifAnimations::reload(const std::string &source) {
        for (Entry &e: entries_) {
            if (!source.empty() && e.source != source) continue;

            Clip *clip = e.clip;
            e.clip = nullptr;
            e.source.clear();
            if (clip) release(clip);
        }
    }

    float GifAnimations::secondsUntilNextFrame(double nowMs) const {
        double soonest = kNever;
        for (const auto &clip: clips_) {
            if (clip->visible && clip->published) soonest = std::min(soonest, clip->nextMs - nowMs);
        }

        if (soonest == kNever) return std::numeric_limits<float>::infinity();

        return soonest > 0.0 ? static_cast<float>(soonest / 1000.0) : 0.0f;
    }

    size_t GifAnimations::framesComposited() const {
        size_t total = 0;
        for (const auto &clip: clips_) total += clip->decoder.framesComposited();

        return total;
    }

    void GifAnimations::rebind(Entry &e, double nowMs, const IAssetSource *assets) {
        Clip *previous = e.clip;
        e.source = e.node->media().imageAsset;
        e.clip = hasGifExtension(e.source) ? acquire(e.source, nowMs, assets) : nullptr;
        if (previous) release(previous);
    }

    GifAnimations::Clip *GifAnimations::acquire(const std::string &source, double nowMs, const IAssetSource *assets) {
        for (const auto &clip: clips_) {
            if (clip->source != source) continue;

            ++clip->users;

            return clip.get();
        }

        std::vector<uint8_t> bytes;
        if (!assets || !assets->read(source, bytes)) return nullptr;

        auto clip = std::make_unique<Clip>();
        if (!clip->decoder.open(std::move(bytes)) || clip->decoder.frameCount() < 2) return nullptr;

        clip->source = source;
        clip->asset = newGeneratedImageName("gif");
        clip->timeline = GifTimeline(clip->decoder.frameDelaysMs(), clip->decoder.plays());
        clip->startMs = nowMs;
        clip->users = 1;
        clips_.push_back(std::move(clip));

        return clips_.back().get();
    }

    void GifAnimations::release(Clip *clip) {
        if (--clip->users > 0) return;

        if (clip->published) {
            releaseGeneratedImage(clip->asset);
            released_.push_back(clip->asset);
        }

        clips_.erase(std::find_if(clips_.begin(), clips_.end(), [&](const auto &c) { return c.get() == clip; }));
    }

    void GifAnimations::markVisibility() {
        for (const auto &clip: clips_) clip->visible = false;
        for (const Entry &e: entries_) {
            if (e.clip && hasArea(*e.node)) e.clip->visible = true;
        }
    }

    bool GifAnimations::advance(Clip &clip, double nowMs, const InvalidateTexture &invalidate) {
        if (!clip.visible) return false;

        if (!clip.published) clip.startMs = nowMs;
        GifTimelineStop stop = clip.timeline.at(nowMs - clip.startMs);
        if (fellBehind(clip, stop)) stop = resumeAfterShown(clip, nowMs);
        const bool showsNewFrame = !clip.published || stop.frame != *clip.shown;
        if (showsNewFrame) show(clip, stop.frame, invalidate);
        clip.shownLoop = stop.loop;
        clip.nextMs = stop.final() ? kNever : clip.startMs + stop.untilMs;

        return showsNewFrame;
    }

    bool GifAnimations::fellBehind(const Clip &clip, const GifTimelineStop &stop) const {
        if (!clip.published || stop.frame == *clip.shown) return false;

        return forwardDistance(*clip.shown, stop.frame, clip.timeline.frameCount()) > kMaxGifCatchUpFrames;
    }

    GifTimelineStop GifAnimations::resumeAfterShown(Clip &clip, double nowMs) const {
        const size_t next = (*clip.shown + 1) % clip.timeline.frameCount();
        const uint32_t loop = next == 0 ? clip.shownLoop + 1 : clip.shownLoop;
        const double resumeMs = clip.timeline.startOf(next, loop);
        clip.startMs = nowMs - resumeMs;

        return clip.timeline.at(resumeMs);
    }

    void GifAnimations::show(Clip &clip, size_t frame, const InvalidateTexture &invalidate) {
        clip.decoder.seek(frame);
        publishGeneratedImage(clip.asset, clip.decoder.width(), clip.decoder.height(), clip.decoder.pixels());
        if (clip.published && invalidate) invalidate(clip.asset);
        clip.published = true;
        clip.shown = frame;
        ++framesShown_;
    }

    bool GifAnimations::assignFrames() {
        bool changed = false;
        for (Entry &e: entries_) {
            std::string &asset = e.node->editMedia().gif.asset;
            if (e.clip && e.clip->published) {
                if (asset == e.clip->asset) continue;

                asset = e.clip->asset;
                changed = true;
            } else if (!asset.empty()) {
                asset.clear();
                changed = true;
            }
        }

        return changed;
    }

    void GifAnimations::flushReleased(const InvalidateTexture &invalidate) {
        if (invalidate) {
            for (const std::string &asset: released_) invalidate(asset);
        }

        released_.clear();
    }
}
