#include "render/backend/scissor_stack.h"

#include <algorithm>
#include <cmath>

namespace creact {
    namespace {
        bool finite(const ClipRect &clip) {
            return std::isfinite(clip.x) && std::isfinite(clip.y) && std::isfinite(clip.w) && std::isfinite(clip.h);
        }

        struct Span {
            int start = 0;
            int length = 0;
        };

        Span clampSpan(float start, float length, float scale, int limit) {
            const float first = std::trunc(start * scale);
            float count = std::trunc(length * scale + 0.5f);
            if (first < 0.0f) count += first;

            const float s = std::clamp(first, 0.0f, float(limit));

            return Span{int(s), int(std::clamp(count, 0.0f, float(limit) - s))};
        }
    }

    ScissorRect intersect(const ScissorRect &a, const ScissorRect &b) {
        const int x0 = std::max(a.x, b.x);
        const int y0 = std::max(a.y, b.y);
        const int x1 = std::min(a.x + a.w, b.x + b.w);
        const int y1 = std::min(a.y + a.h, b.y + b.h);

        return ScissorRect{x0, y0, std::max(0, x1 - x0), std::max(0, y1 - y0)};
    }

    bool contains(const ScissorRect &outer, const ScissorRect &inner) {
        return inner.x >= outer.x && inner.y >= outer.y && inner.x + inner.w <= outer.x + outer.w &&
               inner.y + inner.h <= outer.y + outer.h;
    }

    ScissorRect scissorForClip(const ClipRect &clip, ScissorScale scale, int framebufferW, int framebufferH) {
        if (!finite(clip)) return ScissorRect{};

        const Span x = clampSpan(clip.x, clip.w, scale.x, framebufferW);
        const Span y = clampSpan(clip.y, clip.h, scale.y, framebufferH);

        return ScissorRect{x.start, y.start, x.length, y.length};
    }

    ScissorStack::ScissorStack(int framebufferW, int framebufferH, ScissorScale scale)
        : scale_(scale), framebufferW_(framebufferW), framebufferH_(framebufferH) {
    }

    void ScissorStack::reset(int framebufferW, int framebufferH, ScissorScale scale) {
        stack_.clear();
        bounds_.clear();
        scale_ = scale;
        framebufferW_ = framebufferW;
        framebufferH_ = framebufferH;
    }

    void ScissorStack::push(const ClipRect &clip) {
        const ScissorRect rect = scissorForClip(clip, scale_, framebufferW_, framebufferH_);
        stack_.push_back(stack_.empty() ? rect : intersect(stack_.back(), rect));
    }

    void ScissorStack::pop() {
        if (!stack_.empty()) stack_.pop_back();
    }

    void ScissorStack::pushBound(const ScissorRect &bound) {
        bounds_.push_back(bounds_.empty() ? bound : intersect(bounds_.back(), bound));
    }

    void ScissorStack::popBound() {
        if (!bounds_.empty()) bounds_.pop_back();
    }

    ScissorRect ScissorStack::clipTop() const {
        return stack_.empty() ? ScissorRect{0, 0, framebufferW_, framebufferH_} : stack_.back();
    }

    ScissorRect ScissorStack::top() const {
        return bounds_.empty() ? clipTop() : intersect(clipTop(), bounds_.back());
    }
}
