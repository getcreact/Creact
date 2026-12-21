#ifndef CREACT_RENDER_BACKEND_TEXT_FONT_RESOLVER_H
#define CREACT_RENDER_BACKEND_TEXT_FONT_RESOLVER_H

#include "render/backend/text/font_catalog.h"
#include "render/backend/text/generic_family.h"
#include "render/backend/text/glyph_hit.h"
#include "render/backend/text/kern_cache.h"
#include "render/backend/text/system_fonts.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace creact {
    struct FontStack {
        static constexpr uint32_t kAsciiHits = 128;

        FontFace *primary = nullptr;
        int weight = kFontWeightNormal;
        FontSlant slant = FontSlant::Normal;
        std::vector<StackEntry> entries;
        size_t listedEntries = 0;
        size_t nextSystemFallback = 0;
        std::array<GlyphHit, kAsciiHits> asciiHits{};
        std::unordered_map<uint32_t, GlyphHit> hits;
    };

    class GlyphSearch;

    class FontResolver {
    public:
        explicit FontResolver(FontCatalog &catalog) : catalog_(&catalog) {}

        void clear();

        void invalidate();

        void setSystemFamilies(const SystemFontFamilies &families);

        FontStack *stack(const std::string &family, int weight, FontSlant slant);

        GlyphHit glyphFor(FontStack *stack, uint32_t cp);

        float kerning(FontStack *stack, float size, uint32_t prevCp, uint32_t currCp);

        float kerning(const GlyphHit &prev, const GlyphHit &curr, float size);

    private:
        struct KeyedStack {
            int weight = kFontWeightNormal;
            FontSlant slant = FontSlant::Normal;
            FontStack *stack = nullptr;
            bool stale = false;
        };

        const std::vector<StackEntry> &resolveFamily(std::string_view name, int weight, FontSlant slant);

        std::vector<StackEntry> resolveFamilyUncached(std::string_view name, const std::string &lower, int weight,
                                                      FontSlant slant);

        std::vector<StackEntry> namedFamilyFaces(std::string_view name, const std::string &lower, int weight,
                                                 FontSlant slant);

        std::vector<StackEntry> candidateFaces(const std::string &candidate, GenericFamily generic, int weight,
                                               FontSlant slant);

        std::vector<StackEntry> genericFamilyFaces(GenericFamily generic, int weight, FontSlant slant);

        FontStack *buildStack(const std::string &family, int weight, FontSlant slant);

        void rebuildStale(KeyedStack &keyed, const std::string &family);

        GlyphHit lookupGlyph(FontStack *stack, uint32_t cp);

        std::optional<GlyphHit> findGlyph(FontStack *stack, uint32_t cp);

        bool knownMissing(uint32_t cp) const;

        std::optional<GlyphHit> searchSystemFallback(FontStack *stack, GlyphSearch &search);

        std::optional<GlyphHit> glyphInAnyFace(GlyphSearch &search) const;

        FontCatalog *catalog_;
        std::vector<std::unique_ptr<FontStack>> stacks_;
        std::unordered_map<std::string, std::vector<StackEntry>> resolvedFamilies_;
        std::unordered_map<std::string, std::vector<KeyedStack>> stacksByFamily_;
        std::unordered_map<uint32_t, size_t> missingCps_;
        KernCache kerns_;
        SystemFontFamilies systemFamilies_;
    };
}

#endif
