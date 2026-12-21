#include <doctest/doctest.h>

#include "layout/animation/keyframe_playback.h"
#include "render/style/animation/keyframes.h"
#include "render/style/animation/transition_spec.h"

#include <initializer_list>

namespace creact::test {
    namespace {
        bool contains(const AnimatablePropSet &set, AnimatableProp prop) {
            return set.test(animatablePropIndex(prop));
        }

        Keyframes keyframesWith(std::initializer_list<const char *> keys) {
            KeyframeStop stop;
            for (const char *key: keys) stop.props.emplace_back(key, PropValue{1.0});

            return Keyframes{"test", {stop}, nullptr};
        }
    }

    TEST_CASE("animatable props: a set built from props holds exactly those props") {
        const AnimatablePropSet gaps = animatablePropSet({AnimatableProp::RowGap, AnimatableProp::ColumnGap});
        CHECK(gaps.count() == 2);
        CHECK(contains(gaps, AnimatableProp::RowGap));
        CHECK(contains(gaps, AnimatableProp::ColumnGap));
        CHECK(animatablePropSet({}).none());
    }

    TEST_CASE("animatable props: keyframe tracks name only the keys that animate as props") {
        const Keyframes kf = keyframesWith({"opacity", "marginTop", "content"});
        const KeyframeTracks &tracks = keyframeTracksOf(kf, PrimitiveNode{});
        REQUIRE(tracks.tracks.size() == 3);
        CHECK(tracks.tracks[0].prop == AnimatableProp::Opacity);
        CHECK_FALSE(tracks.tracks[2].prop);

        const AnimatablePropSet props = keyframePropsOf(tracks);
        CHECK(props.count() == 2);
        CHECK(contains(props, AnimatableProp::Opacity));
        CHECK(contains(props, AnimatableProp::MarginTop));
    }
}
