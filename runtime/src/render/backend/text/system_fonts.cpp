#include "render/backend/text/system_fonts.h"

#include "render/backend/text/system_font_platform.h"
#include "render/backend/text/system_font_tables.h"

#include <algorithm>
#include <cstdlib>
#include <ranges>
#include <string_view>
#include <utility>

namespace creact {
    namespace {
        std::string envPath(const char *name) {
            const char *value = std::getenv(name);
            if (!value || !*value) return {};

            std::string path = value;
            std::ranges::replace(path, '\\', '/');
            while (path.size() > 1 && path.back() == '/') path.pop_back();

            return path;
        }

        std::vector<std::string> knownFontRoots() {
#if defined(CREACT_FONTS_WINDOWS)
            const std::string windir = envPath("WINDIR");

            return {(windir.empty() ? std::string("C:/Windows") : windir) + "/Fonts"};
#elif defined(CREACT_FONTS_MACOS)
            return {"/System/Library/Fonts", "/System/Library/Fonts/Supplemental", "/Library/Fonts"};
#elif defined(CREACT_FONTS_IOS)
            return {"/System/Library/Fonts"};
#elif defined(CREACT_FONTS_ANDROID)
            return {"/system/fonts"};
#else
            return {"/usr/share/fonts", "/usr/local/share/fonts"};
#endif
        }
    }

    std::vector<std::string> wellKnownFontFiles(std::string_view lowerFamily) {
        const std::span<const WellKnownFamily> known = wellKnownFamilyFiles();
        const auto family = std::ranges::find_if(known,
                                                 [&](const WellKnownFamily &k) { return lowerFamily == k.family; });
        if (family == known.end()) return {};

        std::vector<std::string> out;
        for (const std::string &root: knownFontRoots()) {
            for (const auto file: std::views::split(std::string_view(family->files), '|')) {
                out.push_back(root + "/" + std::string(file.begin(), file.end()));
            }
        }

        return out;
    }

    std::vector<std::string_view> wellKnownFontFamilies() {
        std::vector<std::string_view> out;
        for (const WellKnownFamily &known: wellKnownFamilyFiles()) out.emplace_back(known.family);

        return out;
    }

    std::vector<std::string> systemFontDirectories() {
#if defined(CREACT_FONTS_WINDOWS)
        std::vector<std::string> out = knownFontRoots();
        if (const std::string local = envPath("LOCALAPPDATA"); !local.empty()) {
            out.push_back(local + "/Microsoft/Windows/Fonts");
        }
#elif defined(CREACT_FONTS_MACOS)
        std::vector<std::string> out = {"/System/Library/Fonts", "/Library/Fonts"};
        if (const std::string home = envPath("HOME"); !home.empty()) out.push_back(home + "/Library/Fonts");
#elif defined(CREACT_FONTS_IOS)
        std::vector<std::string> out = {"/System/Library/Fonts"};
#elif defined(CREACT_FONTS_ANDROID)
        std::vector<std::string> out = {"/system/fonts", "/product/fonts"};
#else
        std::vector<std::string> out = {"/usr/share/fonts", "/usr/local/share/fonts"};
        if (const std::string home = envPath("HOME"); !home.empty()) {
            out.push_back(home + "/.fonts");
            out.push_back(home + "/.local/share/fonts");
        }
#endif

        return out;
    }

    std::span<const char *const> systemFallbackFontPaths() {
#if defined(CREACT_FONTS_WINDOWS)
        static const std::string kRoot = knownFontRoots().front();
        static const std::string kFiles[] = {kRoot + "/segoeui.ttf", kRoot + "/arial.ttf", kRoot + "/tahoma.ttf"};
        static const char *const kPaths[] = {kFiles[0].c_str(), kFiles[1].c_str(), kFiles[2].c_str()};
#elif defined(CREACT_FONTS_MACOS)
        static constexpr const char *kPaths[] = {
            "/System/Library/Fonts/Helvetica.ttc",
            "/System/Library/Fonts/SFNS.ttf",
            "/System/Library/Fonts/Supplemental/Arial.ttf",
            "/Library/Fonts/Arial.ttf",
        };
#elif defined(CREACT_FONTS_IOS)
        static constexpr const char *kPaths[] = {
            "/System/Library/Fonts/Core/Helvetica.ttc", "/System/Library/Fonts/Cache/Helvetica.ttc",
            "/System/Library/Fonts/Core/SFUI.ttf",      "/System/Library/Fonts/CoreUI/SFUI.ttf",
            "/System/Library/Fonts/Helvetica.ttc",
        };
#elif defined(CREACT_FONTS_ANDROID)
        static constexpr const char *kPaths[] = {
            "/system/fonts/Roboto-Regular.ttf",
            "/system/fonts/RobotoStatic-Regular.ttf",
            "/system/fonts/DroidSans.ttf",
            "/system/fonts/NotoSans-Regular.ttf",
        };
#else
        static constexpr const char *kPaths[] = {
            "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
            "/usr/share/fonts/dejavu/DejaVuSans.ttf",
            "/usr/share/fonts/dejavu-sans-fonts/DejaVuSans.ttf",
            "/usr/share/fonts/truetype/noto/NotoSans-Regular.ttf",
            "/usr/share/fonts/google-noto/NotoSans-Regular.ttf",
            "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
            "/usr/share/fonts/liberation-sans/LiberationSans-Regular.ttf",
        };
#endif

        return kPaths;
    }
}
