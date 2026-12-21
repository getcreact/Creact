#include "render/backend/text/font_catalog.h"

#include "assets/asset_names.h"
#include "assets/asset_sources.h"
#include "core/ascii.h"
#include "diagnostics/log.h"
#include "render/backend/text/font_family.h"
#include "render/backend/text/system_font_index.h"
#include "render/backend/text/system_fonts.h"

#include <algorithm>
#include <cstddef>
#include <utility>

namespace creact {
    namespace {
        constexpr const char *kDefaultFontPaths[] = {
            "fonts/Default-Regular.ttf",
            "fonts/Default.ttf",
        };

        bool isDefaultFontPath(const std::string &path) {
            return std::ranges::any_of(kDefaultFontPaths, [&](const char *p) { return path == p; });
        }

        std::string basenameOf(const std::string &path) {
            return path.substr(path.find_last_of("/\\") + 1);
        }

        size_t extensionDot(const std::string &basename) {
            const size_t dot = basename.find_last_of('.');

            return dot == 0 ? std::string::npos : dot;
        }

        std::string stemOf(const std::string &path) {
            const std::string basename = basenameOf(path);

            return basename.substr(0, extensionDot(basename));
        }

        std::string extensionOf(const std::string &path) {
            const std::string basename = basenameOf(path);
            const size_t dot = extensionDot(basename);

            return dot == std::string::npos ? std::string() : basename.substr(dot);
        }

        std::string_view asText(const std::vector<uint8_t> &bytes) {
            return {reinterpret_cast<const char *>(bytes.data()), bytes.size()};
        }

        FontBytes readFontBytes(const IAssetSource &source, const std::string &path) {
            std::vector<uint8_t> data;
            if (!source.read(path, data) || data.empty()) return nullptr;

            return std::make_shared<const FontData>(std::move(data));
        }
    }

    FontFace *FontCatalog::adoptFace(std::unique_ptr<FontFace> face) {
        return faces_.emplace_back(std::move(face)).get();
    }

    bool FontCatalog::load(IAssetSource &source, const std::string &path, const std::string &name) {
        const FontBytes bytes = readFontBytes(source, path);
        if (!bytes) return false;

        const std::string lower = asciiLowered(name);
        const int count = fontFaceCount(bytes->bytes());
        FontFace *first = nullptr;
        for (int i = 0; i < count; ++i) {
            std::unique_ptr<FontFace> face = makeFontFace(bytes, i);
            if (!face) continue;

            face->name = i == 0 ? lower : lower + "#" + std::to_string(i);
            FontFace *loaded = adoptFace(std::move(face));
            registerFace(loaded);
            if (!first) first = loaded;
        }

        if (!first) {
            CREACT_LOG_WARN("creact: \"%s\" is not a font stb_truetype can read", path.c_str());

            return false;
        }

        byAssetPath_[path] = first;
        CREACT_LOG_INFO("creact: loaded font '%s' from %s", first->name.c_str(), path.c_str());

        return true;
    }

    void FontCatalog::registerFace(FontFace *face) {
        if (face->name.find('#') == std::string::npos) byName_[face->name] = face;

        const FontStem stem = parseFontStem(face->name);
        if (!stem.family.empty()) {
            const FontSlant style = stem.italic ? FontSlant::Italic : FontSlant::Normal;
            families_.add(stem.family, StackEntry{face, {}}, FaceDescriptor{stem.weight, stem.weight, style});
        }

        const FontTableInfo &t = face->tables;
        for (const std::string *family: {&t.family, &t.legacyFamily}) {
            families_.add(*family, StackEntry{face, {}}, describeFace(t));
        }

        for (const std::string *full: {&t.fullName, &t.postScriptName}) {
            if (std::string key = fontNameKey(*full); !key.empty()) byFullName_.emplace(std::move(key), face);
        }

        if (!defaultFace_ || face->name == kDefaultFontName) defaultFace_ = face;
    }

    void FontCatalog::loadAssetFonts(IAssetSource &source) {
        loadDefaultFace(source);
        loadFontDirectory(source);
        loadManifest(source);
    }

    void FontCatalog::loadDefaultFace(IAssetSource &source) {
        if (!loadBundledDefault(source)) loadSystemDefault();
    }

    bool FontCatalog::loadBundledDefault(IAssetSource &source) {
        return std::ranges::any_of(kDefaultFontPaths,
                                   [&](const char *path) { return load(source, path, kDefaultFontName); });
    }

    bool FontCatalog::loadSystemDefault() {
        for (const char *path: systemFallbackFontPaths()) {
            FontFace *face = loadSystemFace(path, 0);
            if (!face) continue;

            adoptAsDefault(face);
            CREACT_LOG_INFO("creact: default font is the system font %s", path);

            return true;
        }

        return false;
    }

    void FontCatalog::adoptAsDefault(FontFace *face) {
        byName_[kDefaultFontName] = face;
        defaultFace_ = face;
    }

    bool FontCatalog::isLoadableFontAsset(const std::string &rel) const {
        return !stemOf(rel).empty() && isFontFileExtension(extensionOf(rel)) && !isDefaultFontPath(rel) &&
               !byAssetPath_.contains(rel);
    }

    void FontCatalog::loadFontDirectory(IAssetSource &source) {
        std::vector<std::string> entries;
        source.list(asset_names::kFontsDir, entries);
        for (const std::string &rel: entries) {
            if (!isLoadableFontAsset(rel)) continue;

            load(source, rel, stemOf(rel));
        }
    }

    FontFace *FontCatalog::loadAssetFace(IAssetSource &source, const std::string &path) {
        if (const auto hit = byAssetPath_.find(path); hit != byAssetPath_.end()) return hit->second;

        return !path.empty() && load(source, path, stemOf(path)) ? byAssetPath_[path] : nullptr;
    }

    FontFace *FontCatalog::loadSourceFace(IAssetSource &source, const FontFaceSource &src, bool &warnedWoff) {
        if (!src.local.empty()) return loadLocalFace(src.local);

        const std::string path = fontUrlToAssetPath(src.url);
        if (isUnsupportedFontFormat(path)) {
            if (!warnedWoff) {
                CREACT_LOG_WARN("creact: @font-face src %s is WOFF/WOFF2, which creact can't read; "
                                "ship a .ttf/.otf next to it",
                                src.url.c_str());
                warnedWoff = true;
            }

            return nullptr;
        }

        if (FontFace *face = loadAssetFace(source, path)) return face;

        const std::string inFonts = std::string(asset_names::kFontsDir) + "/" + basenameOf(path);

        return inFonts != path ? loadAssetFace(source, inFonts) : nullptr;
    }

    FontFace *FontCatalog::loadLocalFace(const std::string &name) {
        if (const auto hit = byFullName_.find(fontNameKey(name)); hit != byFullName_.end()) return hit->second;

        for (const SystemFaceRef &ref: systemFontIndex().findByFullName(name)) {
            if (FontFace *face = loadSystemFace(ref.path, ref.index)) return face;
        }

        return nullptr;
    }

    FontFace *FontCatalog::loadRuleFace(IAssetSource &source, const FontFaceRule &rule, bool &warnedWoff) {
        for (const FontFaceSource &src: rule.src) {
            if (FontFace *face = loadSourceFace(source, src, warnedWoff)) return face;
        }

        return nullptr;
    }

    void FontCatalog::loadManifest(IAssetSource &source) {
        std::vector<uint8_t> json;
        if (!source.read(kFontManifestAsset, json) || json.empty()) return;

        std::string error;
        const std::optional<std::vector<FontFaceRule>> rules = parseFontManifest(asText(json), &error);
        if (!rules) {
            CREACT_LOG_WARN("creact: %s is not valid JSON (%s); @font-face rules ignored", kFontManifestAsset,
                            error.c_str());

            return;
        }

        bool warnedWoff = false;
        for (const FontFaceRule &rule: *rules) {
            FontFace *face = loadRuleFace(source, rule, warnedWoff);
            if (!face) {
                CREACT_LOG_WARN("creact: no usable src for @font-face family '%s'", rule.family.c_str());
                continue;
            }

            declaredFamilies_.add(rule.family, StackEntry{face, rule.unicodeRange},
                                  FaceDescriptor{rule.weightMin, rule.weightMax, rule.style});
        }
    }

    FontFace *FontCatalog::loadSystemFace(const std::string &path, int index) {
        const auto [slot, inserted] = bySystemPath_.try_emplace(path + "#" + std::to_string(index), nullptr);
        if (!inserted) return slot->second;

        FontBytes &bytes = systemBytes_[path];
        if (!bytes) bytes = FontData::fromFile(path);

        std::unique_ptr<FontFace> face = bytes ? makeFontFace(bytes, index) : nullptr;
        if (!face) {
            releaseUnusedSystemBytes(path);

            return nullptr;
        }

        face->name = fontNameKey(face->tables.fullName.empty() ? stemOf(path) : face->tables.fullName);
        slot->second = adoptFace(std::move(face));
        CREACT_LOG_INFO("creact: loaded system font '%s' from %s", slot->second->name.c_str(), path.c_str());

        return slot->second;
    }

    void FontCatalog::releaseUnusedSystemBytes(const std::string &path) {
        const auto slot = systemBytes_.find(path);
        if (slot != systemBytes_.end() && (!slot->second || slot->second.use_count() == 1)) systemBytes_.erase(slot);
    }

    std::vector<StackEntry> FontCatalog::systemFamilyFaces(const std::string &name, int weight, FontSlant slant) {
        std::vector<SystemFaceRef> refs = systemFontIndex().find(name);
        std::vector<FaceDescriptor> descriptors;
        descriptors.reserve(refs.size());
        for (const SystemFaceRef &ref: refs) descriptors.push_back(describeFace(ref.info));

        for (;;) {
            const size_t best = matchFontDescriptor(descriptors, weight, slant);
            if (best >= refs.size()) return {};

            if (FontFace *face = loadSystemFace(refs[best].path, refs[best].index)) return {StackEntry{face, {}}};

            refs.erase(refs.begin() + static_cast<std::ptrdiff_t>(best));
            descriptors.erase(descriptors.begin() + static_cast<std::ptrdiff_t>(best));
        }
    }

    std::optional<std::vector<StackEntry>> FontCatalog::loadedFamilyFaces(const std::string &lower, int weight,
                                                                          FontSlant slant) const {
        if (auto declared = declaredFamilies_.bestDeclaredFaces(lower, weight, slant)) return declared;

        if (auto family = families_.bestFace(lower, weight, slant)) return family;

        if (const auto exact = byName_.find(lower); exact != byName_.end()) {
            return std::vector{StackEntry{exact->second, {}}};
        }

        if (const auto full = byFullName_.find(lower); full != byFullName_.end()) {
            return std::vector{StackEntry{full->second, {}}};
        }

        return std::nullopt;
    }
}
