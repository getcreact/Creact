#include "render/backend/text/glyph_atlas_store.h"

#include "render/backend/text/atlas_packer.h"

#include <algorithm>
#include <cstring>

namespace creact {
    namespace {
        AtlasRect withGutter(const AtlasRect &slot) {
            constexpr int gutter = GlyphAtlasStore::kGutter;

            return AtlasRect{slot.x - gutter, slot.y - gutter, slot.w + gutter * 2, slot.h + gutter * 2};
        }

        bool overlaps(const AtlasRect &a, const AtlasRect &b) {
            return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h;
        }

        bool holdsPixels(const AtlasRect &slot) {
            return slot.w > 0 && slot.h > 0;
        }

        int usedBottomOf(const AtlasRect &slot) {
            return slot.y + slot.h + GlyphAtlasStore::kGutter;
        }

        size_t bitmapBytes(int size, int bytesPerPixel) {
            return size_t(size) * size_t(size) * size_t(bytesPerPixel);
        }

        void assignUVs(Glyph &glyph, const AtlasRect &slot, int atlasSize) {
            const float size = float(atlasSize);
            glyph.u0 = float(slot.x) / size;
            glyph.v0 = float(slot.y) / size;
            glyph.u1 = float(slot.x + slot.w) / size;
            glyph.v1 = float(slot.y + slot.h) / size;
        }

        template<class Byte>
        struct BitmapView {
            Byte *pixels = nullptr;
            int size = 0;
            int bytesPerPixel = 0;

            Byte *at(int x, int y) const {
                return pixels + (size_t(y) * size_t(size) + size_t(x)) * size_t(bytesPerPixel);
            }
        };

        void copyRect(const BitmapView<const uint8_t> &from, const AtlasRect &src, const BitmapView<uint8_t> &to,
                      int dstX, int dstY) {
            const size_t row = size_t(src.w) * size_t(from.bytesPerPixel);
            for (int y = 0; y < src.h; ++y) std::memcpy(to.at(dstX, dstY + y), from.at(src.x, src.y + y), row);
        }
    }

    GlyphAtlasStore::GlyphAtlasStore(AtlasPageSpec spec) : spec_(spec) {
    }

    GlyphAtlasStore::~GlyphAtlasStore() = default;

    void GlyphAtlasStore::allocate() {
        size_ = spec_.initialSize;
        bitmap_.assign(bitmapBytes(size_, spec_.bytesPerPixel), 0);
        packer_ = std::make_unique<AtlasPacker>(size_, kGutter);
        entries_.clear();
        dirtyRects_.clear();
        usedHeight_ = 0;
        repackPending_ = false;
        frameStartedWithRepack_ = false;
    }

    void GlyphAtlasStore::release() {
        bitmap_.clear();
        bitmap_.shrink_to_fit();
        size_ = 0;
        packer_.reset();
        entries_.clear();
        dirtyRects_.clear();
        usedHeight_ = 0;
        tick_ = 0;
        resetCount_ = 0;
        repackPending_ = false;
        frameStartedWithRepack_ = false;
    }

    const Glyph *GlyphAtlasStore::find(const GlyphKey &key) {
        auto it = entries_.find(key);
        if (it == entries_.end()) return nullptr;

        it->second.lastAccess = ++tick_;

        return &it->second.glyph;
    }

    void GlyphAtlasStore::remember(const GlyphKey &key, const Glyph &glyph) {
        entries_[key] = Entry{glyph, AtlasRect{}, ++tick_};
    }

    bool GlyphAtlasStore::fits(int w, int h) const {
        return w + kGutter * 2 <= spec_.maxSize && h + kGutter * 2 <= spec_.maxSize;
    }

    std::optional<AtlasRect> GlyphAtlasStore::reserve(int w, int h) {
        if (!allocated() || !fits(w, h)) return std::nullopt;

        if (std::optional<AtlasRect> slot = packer_->pack(w, h)) return slot;

        repackPending_ = true;

        return std::nullopt;
    }

    uint8_t *GlyphAtlasStore::pixelsAt(const AtlasRect &slot) {
        return BitmapView<uint8_t>{bitmap_.data(), size_, spec_.bytesPerPixel}.at(slot.x, slot.y);
    }

    Glyph GlyphAtlasStore::place(const GlyphKey &key, const Glyph &metrics, const AtlasRect &slot) {
        Entry entry{metrics, slot, ++tick_};
        assignUVs(entry.glyph, slot, size_);
        entries_[key] = entry;
        noteUsed(slot);
        dirtyRects_.push_back(withGutter(slot));

        return entry.glyph;
    }

    void GlyphAtlasStore::beginFrame() {
        frameStartedWithRepack_ = repackPending_;
        if (!repackPending_) return;

        repackPending_ = false;
        repack();
        markUsedAreaDirty();
        ++resetCount_;
    }

    void GlyphAtlasStore::repack() {
        if (growAndRepack() || evictAndRepack()) return;

        reset();
    }

    void GlyphAtlasStore::markUsedAreaDirty() {
        dirtyRects_.clear();
        if (usedHeight_ > 0) dirtyRects_.push_back(AtlasRect{0, 0, size_, usedHeight_});
    }

    void GlyphAtlasStore::noteUsed(const AtlasRect &slot) {
        usedHeight_ = std::max(usedHeight_, usedBottomOf(slot));
    }

    void GlyphAtlasStore::reset() {
        std::fill(bitmap_.begin(), bitmap_.end(), 0);
        packer_->reset();
        entries_.clear();
        usedHeight_ = 0;
    }

    std::vector<GlyphAtlasStore::EntryRef> GlyphAtlasStore::entriesByAge() const {
        std::vector<EntryRef> byAge;
        byAge.reserve(entries_.size());
        for (const auto &kv: entries_) byAge.push_back(&kv);
        std::sort(byAge.begin(), byAge.end(),
                  [](EntryRef a, EntryRef b) { return a->second.lastAccess < b->second.lastAccess; });

        return byAge;
    }

    bool GlyphAtlasStore::moveInto(const EntryMap::value_type &kv, Layout &layout) const {
        Entry entry = kv.second;
        if (holdsPixels(entry.slot)) {
            const std::optional<AtlasRect> slot = layout.packer->pack(entry.glyph.w, entry.glyph.h);
            if (!slot) return false;

            const BitmapView<const uint8_t> from{bitmap_.data(), size_, spec_.bytesPerPixel};
            const BitmapView<uint8_t> to{layout.bitmap.data(), layout.size, spec_.bytesPerPixel};
            copyRect(from, entry.slot, to, slot->x, slot->y);
            entry.slot = *slot;
            assignUVs(entry.glyph, *slot, layout.size);
            layout.usedHeight = std::max(layout.usedHeight, usedBottomOf(*slot));
        }

        layout.entries.emplace(kv.first, entry);

        return true;
    }

    std::optional<GlyphAtlasStore::Layout> GlyphAtlasStore::layoutOf(int size, std::span<const EntryRef> kept) const {
        Layout layout{
            size, std::vector<uint8_t>(bitmapBytes(size, spec_.bytesPerPixel), 0),
            std::make_unique<AtlasPacker>(size, kGutter), EntryMap{}, 0
        };
        layout.entries.reserve(kept.size());
        for (EntryRef kv: kept) {
            if (!moveInto(*kv, layout)) return std::nullopt;
        }

        return layout;
    }

    void GlyphAtlasStore::adopt(Layout &&layout) {
        size_ = layout.size;
        bitmap_ = std::move(layout.bitmap);
        packer_ = std::move(layout.packer);
        entries_ = std::move(layout.entries);
        usedHeight_ = layout.usedHeight;
    }

    bool GlyphAtlasStore::growAndRepack() {
        if (!canGrow()) return false;

        std::optional<Layout> grown = layoutOf(std::min(size_ * 2, spec_.maxSize), entriesByAge());
        if (!grown) return false;

        adopt(std::move(*grown));

        return true;
    }

    bool GlyphAtlasStore::evictAndRepack() {
        if (entries_.size() < kMinEntriesToEvict) return false;

        const std::vector<EntryRef> byAge = entriesByAge();
        const size_t evictCount = std::max<size_t>(1, size_t(float(byAge.size()) * kEvictFraction));
        std::optional<Layout> kept = layoutOf(size_, std::span(byAge).subspan(evictCount));
        if (!kept) return false;

        adopt(std::move(*kept));

        return true;
    }

    uint64_t GlyphAtlasStore::lastAccessTick(const GlyphKey &key) const {
        auto it = entries_.find(key);

        return it == entries_.end() ? 0 : it->second.lastAccess;
    }

    bool GlyphAtlasStore::verifyNoOverlap() const {
        std::vector<AtlasRect> slots;
        for (const auto &kv: entries_) {
            if (holdsPixels(kv.second.slot)) slots.push_back(kv.second.slot);
        }

        for (size_t i = 0; i < slots.size(); ++i) {
            for (size_t j = i + 1; j < slots.size(); ++j) {
                if (overlaps(slots[i], slots[j])) return false;
            }
        }

        return true;
    }
}
