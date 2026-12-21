#include "layout/animation/keyframe_tracks.h"

#include "layout/animation/animated_props.h"
#include "layout/props/cascade.h"

#include <yoga/Yoga.h>

#include <algorithm>
#include <memory>
#include <utility>

namespace creact {
    namespace {
        KeyframeTrack *trackFor(KeyframeTracks &t, const std::string &key) {
            for (KeyframeTrack &track: t.tracks) {
                if (track.key == key) return &track;
            }

            KeyframeTrack track;
            track.key = key;
            track.prop = animatablePropForKey(key);
            t.tracks.push_back(std::move(track));

            return &t.tracks.back();
        }

        YGConfigConstRef yogaConfigOf(const PrimitiveNode &node) {
            return node.yoga ? YGNodeGetConfig(node.yoga) : YGConfigGetDefault();
        }

        std::shared_ptr<KeyframeTracks> buildTracks(const Keyframes &kf, const PrimitiveNode &node) {
            auto out = std::make_shared<KeyframeTracks>();
            std::vector<const KeyframeStop *> stops;
            for (const KeyframeStop &s: kf.stops) stops.push_back(&s);
            std::ranges::stable_sort(stops, {}, &KeyframeStop::offset);

            for (const KeyframeStop *stop: stops) {
                for (const auto &[key, raw]: stop->props) {
                    KeyframeTrack *track = trackFor(*out, key);
                    KeyframeTrackPoint p;
                    p.offset = std::clamp(stop->offset, 0.0f, 1.0f);
                    p.raw = raw;
                    p.easing = stop->easing;
                    if (track->prop) p.value = animatedValueFromStyle(*track->prop, key, raw, node);

                    if (!track->points.empty() && track->points.back().offset == p.offset)
                        track->points.back() = std::move(p);
                    else track->points.push_back(std::move(p));
                }
            }

            for (KeyframeTrack &track: out->tracks) {
                track.hasStart = !track.points.empty() && track.points.front().offset <= 0.0f;
                track.hasEnd = !track.points.empty() && track.points.back().offset >= 1.0f;
            }

            return out;
        }
    }

    const KeyframeTracks &keyframeTracksOf(const Keyframes &kf, const PrimitiveNode &node) {
        if (!kf.compiled) kf.compiled = buildTracks(kf, node);

        return *kf.compiled;
    }

    AnimatablePropSet keyframePropsOf(const KeyframeTracks &tracks) {
        AnimatablePropSet props;
        for (const KeyframeTrack &track: tracks.tracks) {
            if (track.prop) props.set(animatablePropIndex(*track.prop));
        }

        return props;
    }

    AnimatedValue animatedValueFromStyle(AnimatableProp prop, const std::string &key, const PropValue &value,
                                         const PrimitiveNode &node) {
        const std::unique_ptr<YGNode, decltype(&YGNodeFree)> yoga(YGNodeNewWithConfig(yogaConfigOf(node)), &YGNodeFree);
        PrimitiveNode scratch;
        scratch.yoga = yoga.get();
        applyKey(&scratch, key, value);

        return readAnimatedProp(&scratch, prop);
    }
}
