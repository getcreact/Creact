#ifndef CREACT_RENDER_BACKEND_TEXT_GLYPH_ATLAS_STORE_H
#define CREACT_RENDER_BACKEND_TEXT_GLYPH_ATLAS_STORE_H

#include "render/backend/text/glyph.h"
#include "render/backend/text/glyph_key.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <unordered_map>
#include <vector>

namespace creact {
    struct AtlasRect {
        int x = 0, y = 0, w = 0, h = 0;
    };

    struct AtlasPage {
        int size = 0;
        int bytesPerPixel = 0;
    };

    struct AtlasPageSpec {
        int initialSize = 0;
        int maxSize = 0;
        int bytesPerPixel = 0;

        constexpr AtlasPage initialPage() const { return AtlasPage{initialSize, bytesPerPixel}; }
    };

    inline constexpr AtlasPageSpec kAlphaPage{512, 2048, 1};
    inline constexpr AtlasPageSpec kColorPage{256, 1024, 4};

    enum class AtlasPageKind : uint8_t { Alpha, Color };

    constexpr AtlasPageSpec atlasSpecOf(AtlasPageKind kind) {
        return kind == AtlasPageKind::Color ? kColorPage : kAlphaPage;
    }

    class AtlasPacker;

    class GlyphAtlasStore {
    public:
        static constexpr int kGutter = 2;
        static constexpr size_t kMinEntriesToEvict = 16;
        static constexpr float kEvictFraction = 0.25f;

        explicit GlyphAtlasStore(AtlasPageSpec spec = kAlphaPage);

        ~GlyphAtlasStore();

        void allocate();

        void release();

        bool allocated() const { return !bitmap_.empty(); }

        AtlasPage page() const { return AtlasPage{size_, spec_.bytesPerPixel}; }

        int stride() const { return size_ * spec_.bytesPerPixel; }

        bool canGrow() const { return allocated() && size_ < spec_.maxSize; }

        const Glyph *find(const GlyphKey &key);

        void remember(const GlyphKey &key, const Glyph &glyph);

        bool fits(int w, int h) const;

        std::optional<AtlasRect> reserve(int w, int h);

        uint8_t *pixelsAt(const AtlasRect &slot);

        Glyph place(const GlyphKey &key, const Glyph &metrics, const AtlasRect &slot);

        void beginFrame();

        bool repackPending() const { return repackPending_; }

        bool repackCouldHelp() const { return repackPending_ && (!frameStartedWithRepack_ || canGrow()); }

        const uint8_t *pixels() const { return bitmap_.data(); }

        bool dirty() const { return !dirtyRects_.empty(); }

        const std::vector<AtlasRect> &dirtyRects() const { return dirtyRects_; }

        void clearDirty() { dirtyRects_.clear(); }

        void markUsedAreaDirty();

        size_t glyphCount() const { return entries_.size(); }

        uint32_t resetCount() const { return resetCount_; }

        uint64_t lastAccessTick(const GlyphKey &key) const;

        bool verifyNoOverlap() const;

    private:
        struct Entry {
            Glyph glyph;
            AtlasRect slot;
            uint64_t lastAccess = 0;
        };

        using EntryMap = std::unordered_map<GlyphKey, Entry, GlyphKeyHash>;

        using EntryRef = const EntryMap::value_type *;

        struct Layout {
            int size = 0;
            std::vector<uint8_t> bitmap;
            std::unique_ptr<AtlasPacker> packer;
            EntryMap entries;
            int usedHeight = 0;
        };

        void repack();

        void reset();

        void noteUsed(const AtlasRect &slot);

        bool growAndRepack();

        bool evictAndRepack();

        std::vector<EntryRef> entriesByAge() const;

        std::optional<Layout> layoutOf(int size, std::span<const EntryRef> kept) const;

        bool moveInto(const EntryMap::value_type &kv, Layout &layout) const;

        void adopt(Layout &&layout);

        AtlasPageSpec spec_;
        int size_ = 0;
        std::vector<uint8_t> bitmap_;
        std::unique_ptr<AtlasPacker> packer_;
        EntryMap entries_;
        std::vector<AtlasRect> dirtyRects_;
        int usedHeight_ = 0;
        uint64_t tick_ = 0;
        uint32_t resetCount_ = 0;
        bool repackPending_ = false;
        bool frameStartedWithRepack_ = false;
    };
}

#endif
