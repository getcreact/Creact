#ifndef CREACT_RENDER_BACKEND_TEXT_FONT_CATALOG_H
#define CREACT_RENDER_BACKEND_TEXT_FONT_CATALOG_H

#include "creact/assets.hpp"
#include "render/backend/text/font_face.h"
#include "render/backend/text/font_families.h"
#include "render/backend/text/font_manifest.h"

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace creact {
    class FontCatalog {
    public:
        static constexpr const char *kDefaultFontName = "default";

        bool load(IAssetSource &source, const std::string &path, const std::string &name);

        void loadAssetFonts(IAssetSource &source);

        void clear() { *this = FontCatalog(); }

        bool empty() const { return faces_.empty(); }

        size_t faceCount() const { return faces_.size(); }

        const std::vector<std::unique_ptr<FontFace>> &faces() const { return faces_; }

        FontFace *defaultFace() const { return defaultFace_; }

        std::optional<std::vector<StackEntry>> loadedFamilyFaces(const std::string &lower, int weight,
                                                                 FontSlant slant) const;

        std::vector<StackEntry> systemFamilyFaces(const std::string &name, int weight, FontSlant slant);

    private:
        void loadDefaultFace(IAssetSource &source);

        bool loadBundledDefault(IAssetSource &source);

        bool loadSystemDefault();

        void adoptAsDefault(FontFace *face);

        bool isLoadableFontAsset(const std::string &rel) const;

        void loadFontDirectory(IAssetSource &source);

        void loadManifest(IAssetSource &source);

        FontFace *loadAssetFace(IAssetSource &source, const std::string &path);

        FontFace *loadSourceFace(IAssetSource &source, const FontFaceSource &src, bool &warnedWoff);

        FontFace *loadRuleFace(IAssetSource &source, const FontFaceRule &rule, bool &warnedWoff);

        FontFace *loadLocalFace(const std::string &name);

        FontFace *loadSystemFace(const std::string &path, int index);

        FontFace *adoptFace(std::unique_ptr<FontFace> face);

        void registerFace(FontFace *face);

        void releaseUnusedSystemBytes(const std::string &path);

        std::vector<std::unique_ptr<FontFace>> faces_;
        std::unordered_map<std::string, FontFace *> byName_;
        std::unordered_map<std::string, FontFace *> byFullName_;
        std::unordered_map<std::string, FontFace *> byAssetPath_;
        std::unordered_map<std::string, FontFace *> bySystemPath_;
        std::unordered_map<std::string, FontBytes> systemBytes_;
        FontFamilies families_;
        FontFamilies declaredFamilies_;
        FontFace *defaultFace_ = nullptr;
    };
}

#endif
