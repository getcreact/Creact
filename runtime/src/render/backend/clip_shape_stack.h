#ifndef CREACT_RENDER_BACKEND_CLIP_SHAPE_STACK_H
#define CREACT_RENDER_BACKEND_CLIP_SHAPE_STACK_H

#include "diagnostics/log.h"
#include "render/backend/draw/draw_types.h"

#include <cstring>
#include <utility>
#include <vector>

namespace creact {
    class ClipShapeStack {
    public:
        explicit ClipShapeStack(const std::vector<ClipShape> &shapes) : shapes_(shapes) {}

        explicit ClipShapeStack(std::vector<ClipShape> &&) = delete;

        void reset() {
            stack_.clear();
            uniforms_ = ClipUniforms{};
            changed_ = false;
        }

        void push(int shape) {
            stack_.push_back(shape);
            if (shape >= 0) refresh();
        }

        void pop() {
            if (stack_.empty()) return;

            const int shape = stack_.back();
            stack_.pop_back();
            if (shape >= 0) refresh();
        }

        const ClipUniforms &uniforms() const { return uniforms_; }

        bool active() const { return uniforms_.info[0] > 0.0f; }

        bool takeChanged() { return std::exchange(changed_, false); }

        static const ClipUniforms &none() {
            static const ClipUniforms empty{};

            return empty;
        }

    private:
        static void fill(ClipUniforms &u, int slot, const ClipShape &s) {
            u.matrix[slot][0] = s.toLocal[0];
            u.matrix[slot][1] = s.toLocal[1];
            u.matrix[slot][2] = s.toLocal[2];
            u.matrix[slot][3] = s.toLocal[3];
            u.offset[slot][0] = s.toLocal[4];
            u.offset[slot][1] = s.toLocal[5];
            u.offset[slot][2] = s.halfW;
            u.offset[slot][3] = s.halfH;
            for (int i = 0; i < 4; ++i) u.radii[slot][i] = s.radii[i];
        }

        static void warnOverLimit() {
            diag::warnOnce("clip-shapes",
                           "render: more than %d nested rounded or transformed clips; only the "
                           "innermost %d keep their shape, the outer ones clip to their bounds",
                           kMaxShapedClips, kMaxShapedClips);
        }

        bool isShape(int index) const { return index >= 0 && size_t(index) < shapes_.size(); }

        ClipUniforms innermostUniforms() const {
            ClipUniforms next{};
            int count = 0;
            for (auto it = stack_.rbegin(); it != stack_.rend(); ++it) {
                if (!isShape(*it)) continue;

                if (count == kMaxShapedClips) {
                    warnOverLimit();
                    break;
                }

                fill(next, count++, shapes_[size_t(*it)]);
            }

            next.info[0] = float(count);

            return next;
        }

        void refresh() {
            const ClipUniforms next = innermostUniforms();
            if (std::memcmp(&next, &uniforms_, sizeof(next)) == 0) return;

            uniforms_ = next;
            changed_ = true;
        }

        const std::vector<ClipShape> &shapes_;
        std::vector<int> stack_;
        ClipUniforms uniforms_{};
        bool changed_ = false;
    };
}

#endif
