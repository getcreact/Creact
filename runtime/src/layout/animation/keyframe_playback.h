#ifndef CREACT_LAYOUT_ANIMATION_KEYFRAME_PLAYBACK_H
#define CREACT_LAYOUT_ANIMATION_KEYFRAME_PLAYBACK_H

#include "layout/animation/keyframe_tracks.h"
#include "layout/animation/motion_context.h"
#include "render/style/animator.h"

namespace creact {
    void refreshKeyframeBase(const Keyframes &kf, const PrimitiveNode *node, const StyleTable *styles,
                             KeyframeBase &base);

    MotionTickResult applyKeyframesAt(const KeyframeTracks &tracks, const KeyframeBase &base, double progress,
                                      const Easing &animationEasing, bool beforeFlag, PrimitiveNode *node);

    MotionTickResult revertKeyframes(const KeyframeTracks &tracks, PrimitiveNode *node, const StyleTable *styles);
}

#endif
