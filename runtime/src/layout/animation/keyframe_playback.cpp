#include "layout/animation/keyframe_playback.h"

#include "layout/animation/animated_interpolation.h"
#include "layout/animation/animated_props.h"
#include "layout/animation/paint_interpolation.h"
#include "layout/props/cascade.h"

#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace creact {
    namespace {
        const AnimatedValue kNoValue{};
        const PropValue kNoRaw{};

        struct PointRef {
            float offset = 0;
            const AnimatedValue *value = nullptr;
            const PropValue *raw = nullptr;
            const Easing *easing = nullptr;
        };

        struct TrackView {
            const KeyframeTrack &track;
            const AnimatedValue &baseValue;
            const PropValue &baseRaw;
            const Easing &animationEasing;

            size_t size() const { return track.points.size() + (track.hasStart ? 0 : 1) + (track.hasEnd ? 0 : 1); }

            PointRef at(size_t i) const {
                if (!track.hasStart) {
                    if (i == 0) return {0.0f, &baseValue, &baseRaw, &animationEasing};

                    --i;
                }

                if (i >= track.points.size()) return {1.0f, &baseValue, &baseRaw, &animationEasing};

                const KeyframeTrackPoint &p = track.points[i];

                return {p.offset, &p.value, &p.raw, p.easing ? &*p.easing : &animationEasing};
            }
        };

        std::optional<PropValue> blendRaw(const PropValue &a, const PropValue &b, double t) {
            const auto *da = std::get_if<double>(&a);
            const auto *db = std::get_if<double>(&b);
            if (da && db) return PropValue{*da + (*db - *da) * t};

            const auto *ca = std::get_if<Color>(&a);
            const auto *cb = std::get_if<Color>(&b);
            if (ca && cb) return PropValue{interpolateColor(*ca, *cb, float(t))};

            return std::nullopt;
        }

        size_t segmentAt(const TrackView &view, double progress) {
            size_t i = 0;
            while (i + 1 < view.size() && view.at(i + 1).offset <= progress) ++i;

            return i;
        }

        double easedProgress(const PointRef &a, const PointRef &b, double progress, bool beforeFlag) {
            const double span = b.offset - a.offset;

            return easeApply(*a.easing, span > 0 ? (progress - a.offset) / span : 1.0, beforeFlag);
        }

        void writePoint(const KeyframeTrack &track, const PointRef &p, PrimitiveNode *node) {
            if (track.prop) writeAnimatedProp(node, *track.prop, *p.value);
            else applyKey(node, track.key, *p.raw);
        }

        bool writeBlend(const KeyframeTrack &track, const PointRef &a, const PointRef &b, double eased,
                        PrimitiveNode *node) {
            if (const std::optional<AnimatableProp> prop = track.prop) {
                if (!canInterpolate(*prop, *a.value, *b.value)) return false;

                writeAnimatedProp(node, *prop, interpolate(*prop, *a.value, *b.value, float(eased)));

                return true;
            }

            const std::optional<PropValue> blended = blendRaw(*a.raw, *b.raw, eased);
            if (!blended) return false;

            applyKey(node, track.key, *blended);

            return true;
        }

        void applyTrack(const TrackView &view, double progress, bool beforeFlag, PrimitiveNode *node) {
            if (view.size() == 0) return;

            const size_t i = segmentAt(view, progress);
            const PointRef a = view.at(i);
            if (i + 1 >= view.size()) return writePoint(view.track, a, node);

            const PointRef b = view.at(i + 1);
            const double eased = easedProgress(a, b, progress, beforeFlag);
            if (!writeBlend(view.track, a, b, eased, node)) writePoint(view.track, eased < 0.5 ? a : b, node);
        }

        MotionTickResult effectOf(const KeyframeTrack &track) {
            return {
                .paint = true,
                .inheritance = !track.prop || isInheritedProp(*track.prop),
                .layout = !track.prop || isLayoutProp(*track.prop)
            };
        }

        bool isBackgroundColor(const KeyframeTrack &track) {
            return track.prop == AnimatableProp::BackgroundColor;
        }

        const PropValue *cascadedFor(const PrimitiveNode *node, const StyleTable *styles, const KeyframeTrack &track) {
            if (const PropValue *v = cascadedValue(node, styles, track.key)) return v;

            return isBackgroundColor(track) ? cascadedValue(node, styles, "background") : nullptr;
        }
    }

    void refreshKeyframeBase(const Keyframes &kf, const PrimitiveNode *node, const StyleTable *styles,
                             KeyframeBase &base) {
        const KeyframeTracks &tracks = keyframeTracksOf(kf, *node);
        const bool fresh = base.tracks != kf.compiled;
        if (fresh)
            base = KeyframeBase{
                kf.compiled, std::vector<AnimatedValue>(tracks.tracks.size()),
                std::vector<PropValue>(tracks.tracks.size())
            };

        for (size_t i = 0; i < tracks.tracks.size(); ++i) {
            const KeyframeTrack &track = tracks.tracks[i];
            if (track.hasStart && track.hasEnd) continue;

            const PropValue *v = cascadedFor(node, styles, track);
            if (!v && track.prop == AnimatableProp::TextColor && node->parent) {
                base.raw[i] = PropValue{};
                base.values[i].color = node->parent->paint.textColor;
                continue;
            }

            const PropValue raw = v ? *v : PropValue{};
            if (!fresh && raw == base.raw[i]) continue;

            base.raw[i] = raw;
            if (track.prop) base.values[i] = animatedValueFromStyle(*track.prop, track.key, raw, *node);
        }
    }

    MotionTickResult applyKeyframesAt(const KeyframeTracks &tracks, const KeyframeBase &base, double progress,
                                      const Easing &animationEasing, bool beforeFlag, PrimitiveNode *node) {
        MotionTickResult result;
        for (size_t i = 0; i < tracks.tracks.size(); ++i) {
            const KeyframeTrack &track = tracks.tracks[i];
            const bool haveBase = i < base.values.size();
            const TrackView view{
                track, haveBase ? base.values[i] : kNoValue, haveBase ? base.raw[i] : kNoRaw, animationEasing
            };
            applyTrack(view, progress, beforeFlag, node);
            result.merge(effectOf(track));
        }

        if (result.paint) node->dirtyPaint = true;

        return result;
    }

    MotionTickResult revertKeyframes(const KeyframeTracks &tracks, PrimitiveNode *node, const StyleTable *styles) {
        MotionTickResult result;
        for (const KeyframeTrack &track: tracks.tracks) {
            const bool viaBackground = isBackgroundColor(track) && !cascadedValue(node, styles, track.key) &&
                                       cascadedValue(node, styles, "background");
            applyCascadedKey(node, styles, viaBackground ? std::string("background") : track.key);
            result.merge(effectOf(track));
        }

        node->dirtyPaint = true;

        return result;
    }
}
