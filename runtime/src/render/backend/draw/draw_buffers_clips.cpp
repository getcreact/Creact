#include "render/backend/draw/draw_buffers.h"

#include "render/corner_radii.h"

#include <algorithm>
#include <iterator>

namespace creact {
    namespace {
        ClipRect intersect(const ClipRect &a, const ClipRect &b) {
            const float x0 = std::max(a.x, b.x);
            const float y0 = std::max(a.y, b.y);
            const float x1 = std::min(a.x + a.w, b.x + b.w);
            const float y1 = std::min(a.y + a.h, b.y + b.h);

            return ClipRect{x0, y0, std::max(0.0f, x1 - x0), std::max(0.0f, y1 - y0)};
        }

        bool anyRadius(const float (&radii)[4]) {
            return std::any_of(std::begin(radii), std::end(radii), [](float r) { return r > 0.0f; });
        }

        ClipShape clipShape(const ClipRect &clip, const float (&radii)[4], const Affine2D &inverse) {
            ClipShape shape;
            (Affine2D::translation(-(clip.x + clip.w * 0.5f), -(clip.y + clip.h * 0.5f)) * inverse)
                .store(shape.toLocal);
            shape.halfW = clip.w * 0.5f;
            shape.halfH = clip.h * 0.5f;
            std::copy(std::begin(radii), std::end(radii), std::begin(shape.radii));
            scaleCornerRadii(shape.radii, clip.w, clip.h);

            return shape;
        }
    }

    void DrawBuffers::beginClip(const ClipRect &clip, const float (&radii)[4]) {
        const AffineBounds b = transformedBounds(transform_, clip.x, clip.y, std::max(0.0f, clip.w),
                                                 std::max(0.0f, clip.h));
        DrawCmd cmd = commandFor(DrawKind::BeginClip);
        cmd.clip = ClipRect{b.x0, b.y0, b.x1 - b.x0, b.y1 - b.y0};
        const std::optional<Affine2D> inverse = transform_.inverse();
        if (!inverse) {
            cmd.clip = ClipRect{b.x0, b.y0, 0.0f, 0.0f};
        } else if (!transform_.isAxisAligned() || anyRadius(radii)) {
            cmd.shape = int(shapes_.size());
            shapes_.push_back(clipShape(clip, radii, *inverse));
        }

        clipStack_.push_back(clipStack_.empty() ? cmd.clip : intersect(clipStack_.back(), cmd.clip));
        openClips_.push_back(cmd);
        cmds_.push_back(cmd);
    }

    void DrawBuffers::endClip() {
        if (!clipStack_.empty()) clipStack_.pop_back();

        if (!openClips_.empty()) openClips_.pop_back();

        cmds_.push_back(commandFor(DrawKind::EndClip));
    }

    DrawBuffers::SuspendedClips DrawBuffers::suspendClips(size_t depth) {
        SuspendedClips out;
        if (depth >= clipStack_.size()) return out;

        out.cmds.assign(openClips_.begin() + std::ptrdiff_t(depth), openClips_.end());
        out.bounds.assign(clipStack_.begin() + std::ptrdiff_t(depth), clipStack_.end());
        for (size_t i = 0; i < out.bounds.size(); ++i) endClip();

        return out;
    }

    void DrawBuffers::resumeClips(const SuspendedClips &clips) {
        clipStack_.insert(clipStack_.end(), clips.bounds.begin(), clips.bounds.end());
        openClips_.insert(openClips_.end(), clips.cmds.begin(), clips.cmds.end());
        cmds_.insert(cmds_.end(), clips.cmds.begin(), clips.cmds.end());
    }
}
