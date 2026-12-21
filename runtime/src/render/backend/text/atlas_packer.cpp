#define STB_RECT_PACK_IMPLEMENTATION
#include "render/backend/text/atlas_packer.h"
#undef STB_RECT_PACK_IMPLEMENTATION

namespace creact {
    AtlasPacker::AtlasPacker(int size, int gutter) : nodes_(size_t(size)), size_(size), gutter_(gutter) {
        reset();
    }

    void AtlasPacker::reset() {
        stbrp_init_target(&context_, size_, size_, nodes_.data(), static_cast<int>(nodes_.size()));
    }

    std::optional<AtlasRect> AtlasPacker::pack(int w, int h) {
        stbrp_rect rect{};
        rect.w = w + gutter_ * 2;
        rect.h = h + gutter_ * 2;
        if (!stbrp_pack_rects(&context_, &rect, 1) || !rect.was_packed) return std::nullopt;

        return AtlasRect{rect.x + gutter_, rect.y + gutter_, w, h};
    }
}
