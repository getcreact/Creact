#include "render/backend/text/font_families.h"

#include "core/ascii.h"

#include <algorithm>
#include <ranges>
#include <utility>

namespace creact {
    std::string fontNameKey(std::string_view name) {
        return asciiLowered(std::string(trimAscii(name)));
    }

    void FontFamilies::add(std::string_view family, StackEntry entry, const FaceDescriptor &descriptor) {
        const std::string key = fontNameKey(family);
        if (key.empty()) return;

        Family &members = families_[key];
        const bool duplicate = entry.ranges.empty() && std::ranges::any_of(members, [&](const Member &m) {
                                   return m.entry.face == entry.face && m.descriptor == descriptor;
                               });
        if (!duplicate) members.push_back(Member{std::move(entry), descriptor});
    }

    const FontFamilies::Family *FontFamilies::find(const std::string &key) const {
        const auto family = families_.find(key);

        return family == families_.end() ? nullptr : &family->second;
    }

    std::optional<std::vector<StackEntry>> FontFamilies::bestFace(const std::string &key, int weight,
                                                                  FontSlant slant) const {
        const Family *family = find(key);
        if (!family) return std::nullopt;

        std::vector<FaceDescriptor> descriptors;
        descriptors.reserve(family->size());
        for (const Member &m: *family) descriptors.push_back(m.descriptor);

        const size_t best = matchFontDescriptor(descriptors, weight, slant);

        return best < family->size() ? std::vector{(*family)[best].entry} : std::vector<StackEntry>();
    }

    std::optional<std::vector<StackEntry>> FontFamilies::bestDeclaredFaces(const std::string &key, int weight,
                                                                           FontSlant slant) const {
        const Family *family = find(key);
        if (!family) return std::nullopt;

        std::vector<FaceDescriptor> lastFirst;
        lastFirst.reserve(family->size());
        for (const Member &m: *family | std::views::reverse) lastFirst.push_back(m.descriptor);

        const size_t best = matchFontDescriptor(lastFirst, weight, slant);
        if (best >= lastFirst.size()) return std::vector<StackEntry>();

        std::vector<StackEntry> out;
        for (const Member &m: *family | std::views::reverse) {
            if (m.descriptor == lastFirst[best]) out.push_back(m.entry);
        }

        return out;
    }
}
