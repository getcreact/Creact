#ifndef CREACT_RENDER_BACKEND_TEXT_FONT_FAMILIES_H
#define CREACT_RENDER_BACKEND_TEXT_FONT_FAMILIES_H

#include "render/backend/text/font_manifest.h"
#include "render/backend/text/font_match.h"

#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace creact {
    struct FontFace;

    struct StackEntry {
        FontFace *face = nullptr;
        std::vector<UnicodeRange> ranges;

        bool operator==(const StackEntry &o) const = default;
    };

    std::string fontNameKey(std::string_view name);

    class FontFamilies {
    public:
        void add(std::string_view family, StackEntry entry, const FaceDescriptor &descriptor);

        std::optional<std::vector<StackEntry>> bestFace(const std::string &key, int weight, FontSlant slant) const;

        std::optional<std::vector<StackEntry>> bestDeclaredFaces(const std::string &key, int weight,
                                                                 FontSlant slant) const;

    private:
        struct Member {
            StackEntry entry;
            FaceDescriptor descriptor;
        };

        using Family = std::vector<Member>;

        const Family *find(const std::string &key) const;

        std::unordered_map<std::string, Family> families_;
    };
}

#endif
