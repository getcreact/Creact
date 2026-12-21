#include "render/backend/text/font_atlas.h"

#include "assets/asset_sources.h"
#include "render/backend/text/glyph_plan.h"
#include "render/backend/text/system_font_index.h"

#include <array>

namespace creact {
    namespace {
        class AsciiMetrics {
        public:
            template<class Lookup>
            GlyphMetrics metricsOf(uint32_t cp, Lookup &&lookup) {
                if (cp >= kAscii) return lookup();

                if (!known_[cp]) {
                    metrics_[cp] = lookup();
                    known_[cp] = true;
                }

                return metrics_[cp];
            }

        private:
            static constexpr uint32_t kAscii = 128;

            std::array<GlyphMetrics, kAscii> metrics_;
            std::array<bool, kAscii> known_{};
        };
    }

    FontAtlas::FontAtlas() = default;

    FontAtlas::~FontAtlas() = default;

    bool FontAtlas::loadFonts(IAssetSource &source) {
        systemFontIndex().warm();
        std::lock_guard<std::mutex> lock(mu_);
        if (!alpha_.store.allocated()) alpha_.store.allocate();

        metrics_.clear();
        fonts_.loadAssetFonts(source);

        return !fonts_.empty();
    }

    bool FontAtlas::loadFonts(const std::string &assetsRoot) {
        FilesystemAssetSource source(assetsRoot);

        return loadFonts(source);
    }

    bool FontAtlas::loadFont(IAssetSource &source, const std::string &path, const std::string &name) {
        std::lock_guard<std::mutex> lock(mu_);
        if (!alpha_.store.allocated()) alpha_.store.allocate();

        metrics_.clear();

        return fonts_.load(source, path, name);
    }

    void FontAtlas::unloadFonts() {
        std::lock_guard<std::mutex> lock(mu_);
        releaseAllStorage();
        alpha_.store.release();
        color_.store.release();

        fonts_.clear();
        metrics_.clear();
    }

    void FontAtlas::setSystemFontFamilies(const SystemFontFamilies &families) {
        std::lock_guard<std::mutex> lock(mu_);
        fonts_.setSystemFamilies(families);
    }

    bool FontAtlas::hasFonts() const {
        std::lock_guard<std::mutex> lock(mu_);

        return !fonts_.empty();
    }

    bool FontAtlas::wantsRetryFrame() const {
        std::lock_guard<std::mutex> lock(mu_);

        return alpha_.store.repackCouldHelp() || color_.store.repackCouldHelp();
    }

    void FontAtlas::dropGpuStorage() {
        std::lock_guard<std::mutex> lock(mu_);
        releaseAllStorage();
    }

    void FontAtlas::releaseStorage(AtlasPageKind kind, Page &page) {
        if (page.storageSize != 0) releasePageStorage(kind);

        page.storageSize = 0;
    }

    void FontAtlas::releaseAllStorage() {
        releaseStorage(AtlasPageKind::Alpha, alpha_);
        releaseStorage(AtlasPageKind::Color, color_);
    }

    void FontAtlas::flush() {
        std::lock_guard<std::mutex> lock(mu_);
        flushPage(AtlasPageKind::Alpha, alpha_);
        flushPage(AtlasPageKind::Color, color_);
    }

    void FontAtlas::flushPage(AtlasPageKind kind, Page &page) {
        if (!page.store.allocated() || !ensurePageStorage(kind, page) || !page.store.dirty()) return;

        if (uploadAtlas(AtlasUpload{kind, page.store.pixels(), page.store.page(), &page.store.dirtyRects()})) {
            page.store.clearDirty();
        }
    }

    bool FontAtlas::ensurePageStorage(AtlasPageKind kind, Page &page) {
        const AtlasPage current = page.store.page();
        if (page.storageSize == current.size) return true;

        releaseStorage(kind, page);
        if (!ensureAtlasStorage(kind, current)) return false;

        page.storageSize = current.size;
        page.store.markUsedAreaDirty();

        return true;
    }

    void FontAtlas::beginFrame() {
        std::lock_guard<std::mutex> lock(mu_);
        alpha_.store.beginFrame();
        color_.store.beginFrame();
    }

    void *FontAtlas::findFont(const std::string &family, int weight) {
        return findFontStyled(family, weight, FontSlant::Normal);
    }

    void *FontAtlas::findFontStyled(const std::string &family, int weight, FontSlant slant) {
        std::lock_guard<std::mutex> lock(mu_);

        return fonts_.stack(family, weight, slant);
    }

    FontStack *FontAtlas::stackOrDefault(void *font) {
        return font ? static_cast<FontStack *>(font) : fonts_.defaultStack();
    }

    Glyph FontAtlas::glyph(void *font, float size, int weight, uint32_t cp, int subpixelPhase) {
        std::lock_guard<std::mutex> lock(mu_);
        const GlyphKey key = glyphKeyForCodepoint(fonts_, stackOrDefault(font), size, weight, cp, subpixelPhase);
        if (!key.face || !alpha_.store.allocated()) return Glyph{};

        return packer_.glyph(key);
    }

    void FontAtlas::glyphLayers(void *font, float size, int weight, uint32_t cp, int subpixelPhase,
                                std::vector<GlyphLayer> &out) {
        std::lock_guard<std::mutex> lock(mu_);
        out.clear();
        const GlyphKey base = glyphKeyForCodepoint(fonts_, stackOrDefault(font), size, weight, cp, subpixelPhase);
        if (!base.face || !alpha_.store.allocated()) return;

        for (const ColorLayer &layer: base.face->colors.layersOf(base.glyph)) {
            GlyphKey key = base;
            key.glyph = layer.glyph;
            out.push_back(GlyphLayer{packer_.glyph(key), layer.color});
        }
    }

    GlyphMetrics FontAtlas::glyphMetrics(void *font, float size, int weight, uint32_t cp) {
        std::lock_guard<std::mutex> lock(mu_);

        return cachedMetrics(glyphKeyForCodepoint(fonts_, stackOrDefault(font), size, weight, cp, 0));
    }

    GlyphMetrics FontAtlas::cachedMetrics(const GlyphKey &key) {
        if (!key.face) return GlyphMetrics{};

        auto it = metrics_.find(key);
        if (it == metrics_.end()) it = metrics_.emplace(key, planGlyph(key).metrics).first;

        return it->second;
    }

    LineMetrics FontAtlas::lineMetrics(void *font, float size) {
        std::lock_guard<std::mutex> lock(mu_);
        const FontStack *stack = stackOrDefault(font);

        return fonts_.lineMetrics(stack ? stack->primary : nullptr, size);
    }

    float FontAtlas::kerning(void *font, float size, uint32_t prevCp, uint32_t currCp) {
        std::lock_guard<std::mutex> lock(mu_);

        return fonts_.kerning(stackOrDefault(font), size, prevCp, currCp);
    }

    void FontAtlas::glyphAdvances(void *font, float size, int weight, std::span<const uint32_t> cps,
                                  std::span<GlyphAdvance> out) {
        std::lock_guard<std::mutex> lock(mu_);
        FontStack *stack = stackOrDefault(font);
        AsciiMetrics ascii;
        GlyphHit prev;
        for (size_t i = 0; i < cps.size(); ++i) {
            const GlyphHit hit = fonts_.glyphFor(stack, cps[i]);
            const GlyphMetrics metrics = ascii.metricsOf(
                cps[i], [&] { return cachedMetrics(glyphKeyForHit(stack, hit, size, weight, 0)); });
            const bool kerns = i > 0 && cps[i - 1] != 0 && cps[i] != 0;
            out[i] = GlyphAdvance{metrics.valid, metrics.advance, kerns ? fonts_.kerning(prev, hit, size) : 0.0f};
            prev = hit;
        }
    }

    std::string FontAtlas::primaryFaceName(void *font) {
        std::lock_guard<std::mutex> lock(mu_);
        const FontStack *stack = stackOrDefault(font);

        return stack && stack->primary ? stack->primary->name : std::string();
    }

    std::string FontAtlas::glyphFaceName(void *font, uint32_t cp) {
        std::lock_guard<std::mutex> lock(mu_);
        const GlyphHit hit = fonts_.glyphFor(stackOrDefault(font), cp);

        return hit.face ? hit.face->name : std::string();
    }

    bool FontAtlas::synthesizesOblique(void *font, uint32_t cp) {
        std::lock_guard<std::mutex> lock(mu_);
        FontStack *stack = stackOrDefault(font);

        return FontLibrary::synthesizesOblique(stack, fonts_.glyphFor(stack, cp).face);
    }
}
