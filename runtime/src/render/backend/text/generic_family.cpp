#include "render/backend/text/generic_family.h"

#include "render/backend/text/font_family.h"
#include "render/backend/text/system_font_tables.h"

#include <algorithm>
#include <iterator>
#include <utility>

namespace creact {
    namespace {
        void appendUnique(std::string name, std::vector<std::string> &out) {
            if (std::ranges::find(out, name) == out.end()) out.push_back(std::move(name));
        }

        void appendFamilies(std::string_view list, std::vector<std::string> &out) {
            for (std::string &name: parseFontFamilyList(list)) appendUnique(std::move(name), out);
        }

        void appendFamilyAndFile(const std::string &family, const std::string &file, std::vector<std::string> &out) {
            appendFamilies(family, out);
            if (!file.empty()) appendUnique(file, out);
        }

        void appendHostChoice(const SystemFontFamilies &host, GenericFamily generic, std::vector<std::string> &out) {
            switch (generic) {
                case GenericFamily::SystemUi:
                case GenericFamily::SansSerif: return appendFamilyAndFile(host.sans, host.sansFile, out);
                case GenericFamily::Serif: return appendFamilyAndFile(host.serif, host.serifFile, out);
                case GenericFamily::Monospace: return appendFamilyAndFile(host.mono, host.monoFile, out);
                case GenericFamily::Emoji: return appendFamilyAndFile(host.emoji, host.emojiFile, out);
                default: return;
            }
        }

        const char *defaultFor(GenericFamily generic) {
            const GenericFamilyDefaults &defaults = genericFamilyDefaults();
            switch (generic) {
                case GenericFamily::SystemUi: return defaults.systemUi;
                case GenericFamily::SansSerif: return defaults.sans;
                case GenericFamily::Serif: return defaults.serif;
                case GenericFamily::Monospace: return defaults.mono;
                case GenericFamily::Cursive: return defaults.cursive;
                case GenericFamily::Fantasy: return defaults.fantasy;
                case GenericFamily::Emoji: return defaults.emoji;
                case GenericFamily::Math: return defaults.math;
                case GenericFamily::Fangsong: return defaults.fangsong;
                case GenericFamily::Rounded: return defaults.rounded;
                default: return "";
            }
        }
    }

    GenericFamily genericFamilyOf(std::string_view lowerName) {
        static constexpr std::pair<std::string_view, GenericFamily> kGenerics[] = {
            {"system-ui", GenericFamily::SystemUi},
            {"-apple-system", GenericFamily::SystemUi},
            {"blinkmacsystemfont", GenericFamily::SystemUi},
            {"ui-sans-serif", GenericFamily::SansSerif},
            {"sans-serif", GenericFamily::SansSerif},
            {"serif", GenericFamily::Serif},
            {"ui-serif", GenericFamily::Serif},
            {"monospace", GenericFamily::Monospace},
            {"ui-monospace", GenericFamily::Monospace},
            {"cursive", GenericFamily::Cursive},
            {"fantasy", GenericFamily::Fantasy},
            {"emoji", GenericFamily::Emoji},
            {"math", GenericFamily::Math},
            {"fangsong", GenericFamily::Fangsong},
            {"ui-rounded", GenericFamily::Rounded},
        };
        const auto hit = std::ranges::find_if(kGenerics, [&](const auto &g) { return g.first == lowerName; });

        return hit == std::end(kGenerics) ? GenericFamily::None : hit->second;
    }

    std::vector<std::string> genericFamilyCandidates(GenericFamily generic, const SystemFontFamilies &host) {
        std::vector<std::string> out;
        if (generic == GenericFamily::None) return out;

        appendHostChoice(host, generic, out);
        appendFamilies(defaultFor(generic), out);
        if (generic != GenericFamily::SansSerif && generic != GenericFamily::SystemUi) {
            appendHostChoice(host, GenericFamily::SansSerif, out);
            appendFamilies(genericFamilyDefaults().sans, out);
        }

        return out;
    }
}
