#ifndef CREACT_RENDER_BACKEND_SCISSOR_STACK_H
#define CREACT_RENDER_BACKEND_SCISSOR_STACK_H

#include "render/backend/draw/draw_types.h"

#include <vector>

namespace creact {
    struct ScissorRect {
        int x = 0, y = 0, w = 0, h = 0;

        bool empty() const { return w <= 0 || h <= 0; }

        bool operator==(const ScissorRect &o) const = default;
    };

    struct ScissorScale {
        float x = 1.0f;
        float y = 1.0f;
    };

    ScissorRect intersect(const ScissorRect &a, const ScissorRect &b);

    bool contains(const ScissorRect &outer, const ScissorRect &inner);

    ScissorRect scissorForClip(const ClipRect &clip, ScissorScale scale, int framebufferW, int framebufferH);

    class ScissorStack {
    public:
        ScissorStack(int framebufferW, int framebufferH, ScissorScale scale);

        void reset(int framebufferW, int framebufferH, ScissorScale scale);

        void push(const ClipRect &clip);

        void pop();

        void pushBound(const ScissorRect &bound);

        void popBound();

        bool empty() const { return stack_.empty() && bounds_.empty(); }

        ScissorRect top() const;

    private:
        ScissorRect clipTop() const;

        std::vector<ScissorRect> stack_;
        std::vector<ScissorRect> bounds_;
        ScissorScale scale_;
        int framebufferW_;
        int framebufferH_;
    };
}

#endif
