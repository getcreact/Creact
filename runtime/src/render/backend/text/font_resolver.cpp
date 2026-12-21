#include "render/backend/text/font_resolver.h"

#include "core/ascii.h"
#include "render/backend/text/font_family.h"
#include "render/backend/text/generic_family.h"
#include "render/backend/text/glyph_search.h"
#include "render/backend/text/system_font_tables.h"

#include <algorithm>
#include <ranges>
#include <span>
#include <utility>

namespace creact {
    namespace {
        constexpr uint32_t kSpace = 0x20;

        std::string familyKey(const std::string &family, int weight, FontSlant slant) {
            return family + '\x1f' + std::to_string(weight) + '\x1f' + char('0' + int(slant));
        }

        bool hasEntry(const std::vector<StackEntry> &entries, const StackEntry &entry) {
            return entry.ranges.empty() && std::ranges::any_of(entries, [&](const StackEntry &e) {
                       return e.face == entry.face && e.ranges.empty();
                   });
        }

        void appendMissing(std::vector<StackEntry> &entries, const std::vector<StackEntry> &resolved) {
            for (const StackEntry &entry: resolved) {
                if (!hasEntry(entries, entry)) entries.push_back(entry);
            }
        }

        std::span<const StackEntry> listed(const FontStack &stack) {
            return std::span(stack.entries).first(stack.listedEntries);
        }

        bool sameResolution(const FontStack &a, const FontStack &b) {
            return a.primary == b.primary && std::ranges::equal(listed(a), listed(b));
        }

        FontFace *primaryFaceOf(const std::vector<StackEntry> &entries, FontFace *defaultFace) {
            const auto coversSpace = [](const StackEntry &e) { return unicodeRangeCovers(e.ranges, kSpace); };
            if (const auto primary = std::ranges::find_if(entries, coversSpace); primary != entries.end()) {
                return primary->face;
            }

            return entries.empty() ? defaultFace : entries.front().face;
        }

        bool isNotdef(const GlyphHit &hit) {
            return hit.glyphIndex == 0;
        }

        void forgetNotdefHits(FontStack &stack) {
            std::erase_if(stack.hits, [](const auto &cached) { return isNotdef(cached.second); });
            for (GlyphHit &hit: stack.asciiHits) {
                if (isNotdef(hit)) hit = GlyphHit{};
            }
        }
    }

    void FontResolver::clear() {
        FontResolver empty(*catalog_);
        empty.systemFamilies_ = std::move(systemFamilies_);
        *this = std::move(empty);
    }

    void FontResolver::invalidate() {
        resolvedFamilies_.clear();
        for (auto &[family, variants]: stacksByFamily_) {
            for (KeyedStack &keyed: variants) keyed.stale = true;
        }

        for (const std::unique_ptr<FontStack> &stack: stacks_) forgetNotdefHits(*stack);

        missingCps_.clear();
    }

    void FontResolver::setSystemFamilies(const SystemFontFamilies &families) {
        if (families == systemFamilies_) return;

        systemFamilies_ = families;
        invalidate();
    }

    const std::vector<StackEntry> &FontResolver::resolveFamily(std::string_view name, int weight, FontSlant slant) {
        static const std::vector<StackEntry> kNone;
        name = trimAscii(name);
        const std::string lower = asciiLowered(std::string(name));
        if (lower.empty()) return kNone;

        std::string key = familyKey(lower, weight, slant);
        if (const auto hit = resolvedFamilies_.find(key); hit != resolvedFamilies_.end()) return hit->second;

        std::vector<StackEntry> resolved = resolveFamilyUncached(name, lower, weight, slant);

        return resolvedFamilies_.insert_or_assign(std::move(key), std::move(resolved)).first->second;
    }

    std::vector<StackEntry> FontResolver::namedFamilyFaces(std::string_view name, const std::string &lower, int weight,
                                                           FontSlant slant) {
        if (std::optional<std::vector<StackEntry>> loaded = catalog_->loadedFamilyFaces(lower, weight, slant)) {
            return std::move(*loaded);
        }

        return catalog_->systemFamilyFaces(std::string(name), weight, slant);
    }

    std::vector<StackEntry> FontResolver::resolveFamilyUncached(std::string_view name, const std::string &lower,
                                                                int weight, FontSlant slant) {
        const GenericFamily generic = genericFamilyOf(lower);
        if (generic == GenericFamily::None) return namedFamilyFaces(name, lower, weight, slant);

        if (std::optional<std::vector<StackEntry>> loaded = catalog_->loadedFamilyFaces(lower, weight, slant)) {
            return std::move(*loaded);
        }

        return genericFamilyFaces(generic, weight, slant);
    }

    std::vector<StackEntry> FontResolver::candidateFaces(const std::string &candidate, GenericFamily generic,
                                                         int weight, FontSlant slant) {
        const std::string lower = fontNameKey(candidate);
        const GenericFamily candidateGeneric = genericFamilyOf(lower);
        if (candidateGeneric == GenericFamily::None) return resolveFamily(candidate, weight, slant);

        return candidateGeneric == generic ? namedFamilyFaces(candidate, lower, weight, slant)
                                           : std::vector<StackEntry>();
    }

    std::vector<StackEntry> FontResolver::genericFamilyFaces(GenericFamily generic, int weight, FontSlant slant) {
        for (const std::string &candidate: genericFamilyCandidates(generic, systemFamilies_)) {
            if (std::vector<StackEntry> faces = candidateFaces(candidate, generic, weight, slant); !faces.empty()) {
                return faces;
            }
        }

        return {};
    }

    FontStack *FontResolver::buildStack(const std::string &family, int weight, FontSlant slant) {
        FontStack *stack = stacks_.emplace_back(std::make_unique<FontStack>()).get();
        stack->weight = weight;
        stack->slant = slant;
        for (const std::string &name: parseFontFamilyList(family)) {
            appendMissing(stack->entries, resolveFamily(name, weight, slant));
        }

        stack->primary = primaryFaceOf(stack->entries, catalog_->defaultFace());
        const StackEntry fallback{catalog_->defaultFace(), {}};
        if (catalog_->defaultFace() && !hasEntry(stack->entries, fallback)) stack->entries.push_back(fallback);

        stack->listedEntries = stack->entries.size();

        return stack;
    }

    void FontResolver::rebuildStale(KeyedStack &keyed, const std::string &family) {
        FontStack *built = buildStack(family, keyed.weight, keyed.slant);
        if (sameResolution(*keyed.stack, *built)) stacks_.pop_back();
        else keyed.stack = built;

        keyed.stale = false;
    }

    FontStack *FontResolver::stack(const std::string &family, int weight, FontSlant slant) {
        if (!catalog_->defaultFace()) return nullptr;

        weight = std::clamp(weight, 1, 1000);
        std::vector<KeyedStack> &variants = stacksByFamily_[family];
        const auto keyed = std::ranges::find_if(
            variants, [&](const KeyedStack &k) { return k.weight == weight && k.slant == slant; });
        if (keyed == variants.end()) {
            FontStack *built = buildStack(family, weight, slant);
            variants.push_back(KeyedStack{weight, slant, built, false});

            return built;
        }

        if (keyed->stale) rebuildStale(*keyed, family);

        return keyed->stack;
    }

    std::optional<GlyphHit> FontResolver::searchSystemFallback(FontStack *stack, GlyphSearch &search) {
        const std::span<const char *const> chain = systemFallbackFamilies();
        while (stack->nextSystemFallback < chain.size()) {
            std::optional<GlyphHit> hit;
            for (const StackEntry &entry:
                 resolveFamily(chain[stack->nextSystemFallback++], stack->weight, stack->slant)) {
                if (hasEntry(stack->entries, entry)) continue;

                if (!hit) hit = search.inked(glyphInEntry(entry, search.codepoint()));
                stack->entries.push_back(entry);
            }

            if (hit) return hit;
        }

        return std::nullopt;
    }

    std::optional<GlyphHit> FontResolver::glyphInAnyFace(GlyphSearch &search) const {
        for (const std::unique_ptr<FontFace> &face: catalog_->faces()) {
            if (std::optional<GlyphHit> hit = search.inked(glyphInFace(face.get(), search.codepoint()))) return hit;
        }

        return std::nullopt;
    }

    bool FontResolver::knownMissing(uint32_t cp) const {
        const auto missing = missingCps_.find(cp);

        return missing != missingCps_.end() && missing->second == catalog_->faceCount();
    }

    std::optional<GlyphHit> FontResolver::findGlyph(FontStack *stack, uint32_t cp) {
        GlyphSearch search = GlyphSearch::of(cp);
        if (std::optional<GlyphHit> hit = inkedGlyphIn(stack->entries, search)) return hit;

        if (knownMissing(cp)) return search.fallback();

        if (std::optional<GlyphHit> hit = searchSystemFallback(stack, search)) return hit;

        if (std::optional<GlyphHit> hit = glyphInAnyFace(search)) return hit;

        return search.fallback();
    }

    GlyphHit FontResolver::lookupGlyph(FontStack *stack, uint32_t cp) {
        if (const std::optional<GlyphHit> hit = findGlyph(stack, cp)) return *hit;

        missingCps_[cp] = catalog_->faceCount();

        return GlyphHit{stack->primary, 0};
    }

    GlyphHit FontResolver::glyphFor(FontStack *stack, uint32_t cp) {
        if (!stack) return GlyphHit{};

        if (cp < FontStack::kAsciiHits) {
            GlyphHit &hit = stack->asciiHits[cp];
            if (!hit.face) hit = lookupGlyph(stack, cp);

            return hit;
        }

        if (const auto cached = stack->hits.find(cp); cached != stack->hits.end()) return cached->second;

        return stack->hits.emplace(cp, lookupGlyph(stack, cp)).first->second;
    }

    float FontResolver::kerning(FontStack *stack, float size, uint32_t prevCp, uint32_t currCp) {
        if (!stack || prevCp == 0 || currCp == 0) return 0.0f;

        return kerning(glyphFor(stack, prevCp), glyphFor(stack, currCp), size);
    }

    float FontResolver::kerning(const GlyphHit &prev, const GlyphHit &curr, float size) {
        if (!prev.face || prev.face != curr.face || isNotdef(prev) || isNotdef(curr) || prev.face->kerning.empty()) {
            return 0.0f;
        }

        const int advance = kerns_.adjustment(*prev.face, prev.glyphIndex, curr.glyphIndex);
        if (advance == 0) return 0.0f;

        return float(advance) * stbtt_ScaleForMappingEmToPixels(&prev.face->info, size);
    }
}
