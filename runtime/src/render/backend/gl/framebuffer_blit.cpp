#include "render/backend/gl/framebuffer_blit.h"

namespace creact {
    void blitFramebuffer(const BlitSide &from, const BlitSide &to, GLenum filter) {
        const ScissorRect &a = from.rect;
        const ScissorRect &b = to.rect;
        if (a.empty() || b.empty()) return;

        glBindFramebuffer(GL_READ_FRAMEBUFFER, from.framebuffer);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, to.framebuffer);
        glBlitFramebuffer(a.x, from.height - a.y - a.h, a.x + a.w, from.height - a.y, b.x, to.height - b.y - b.h,
                          b.x + b.w, to.height - b.y, GL_COLOR_BUFFER_BIT, filter);
    }
}
