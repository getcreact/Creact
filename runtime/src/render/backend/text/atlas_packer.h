#ifndef CREACT_RENDER_BACKEND_TEXT_ATLAS_PACKER_H
#define CREACT_RENDER_BACKEND_TEXT_ATLAS_PACKER_H

#include "render/backend/text/glyph_atlas_store.h"

#include <stb_rect_pack.h>

#include <optional>
#include <vector>

namespace creact {
    class AtlasPacker {
    public:
        AtlasPacker(int size, int gutter);

        void reset();

        std::optional<AtlasRect> pack(int w, int h);

    private:
        stbrp_context context_{};
        std::vector<stbrp_node> nodes_;
        int size_;
        int gutter_;
    };
}

#endif
