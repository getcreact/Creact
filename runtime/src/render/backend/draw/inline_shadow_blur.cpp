#include "render/backend/draw/inline_shadow_blur.h"

#include <algorithm>

namespace creact {
    void textsWithInlineShadowBlur(const DrawList &list, std::vector<TextInstance> &out) {
        out.assign(list.texts().begin(), list.texts().end());
        for (const DrawCmd &cmd: list.commands()) {
            if (cmd.kind != DrawKind::TextShadow) continue;

            const size_t end = std::min(cmd.instanceFirst + cmd.instanceCount, out.size());
            for (size_t i = cmd.instanceFirst; i < end; ++i) out[i].blur = cmd.shadowBlur;
        }
    }
}
