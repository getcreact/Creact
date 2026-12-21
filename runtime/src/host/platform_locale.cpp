#include "host/platform_locale.h"

#include "core/ascii.h"

#include <algorithm>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#if defined(CREACT_BACKEND_SDL3GPU)
#include <SDL3/SDL.h>
#endif

namespace creact {
    namespace {
        bool localeChar(char c) {
            return isAsciiAlpha(c) || isAsciiDigit(c) || c == '-' || c == '_';
        }

        bool zoneChar(char c) {
            return isAsciiAlpha(c) || isAsciiDigit(c) || c == '/' || c == '_' || c == '+' || c == '-';
        }

        bool validTimeZone(std::string_view zone) {
            return zone.size() <= 64 && std::ranges::all_of(zone, zoneChar);
        }

        std::optional<std::string> localeTag(std::string_view tag) {
            if (tag.empty() || tag.size() > 64 || !isAsciiAlpha(tag[0])) return std::nullopt;

            std::string out;
            for (const char c: tag) {
                if (!localeChar(c)) return std::nullopt;

                out += c == '_' ? '-' : c;
            }

            return out;
        }
    }

    void resolveLocale(const PlatformConventions &in, PlatformConventions &out, ConventionProblems &problems) {
        if (!in.locale.empty()) {
            const std::optional<std::string> locale = localeTag(in.locale);
            if (!locale) problems.add("locale", in.locale);

            out.locale = locale.value_or(std::string{});
        }

        out.languages.clear();
        for (const std::string &language: in.languages) {
            if (std::optional<std::string> tag = localeTag(language)) out.languages.push_back(std::move(*tag));
            else problems.add("languages entry", language);
        }

        if (!validTimeZone(in.timeZone)) {
            problems.add("time_zone", in.timeZone);
            out.timeZone.clear();
        }
    }

    PlatformConventions withOsLocale(PlatformConventions c) {
#if defined(CREACT_BACKEND_SDL3GPU)
        if (!c.locale.empty()) return c;

        int count = 0;
        SDL_Locale **locales = SDL_GetPreferredLocales(&count);
        if (!locales) return c;

        std::vector<std::string> tags;
        for (int i = 0; i < count && locales[i]; ++i) {
            if (!locales[i]->language || !*locales[i]->language) continue;

            std::string tag = locales[i]->language;
            if (locales[i]->country && *locales[i]->country) tag += std::string("-") + locales[i]->country;

            tags.push_back(std::move(tag));
        }
        SDL_free(locales);

        if (tags.empty()) return c;

        c.locale = tags.front();
        if (c.languages.empty()) c.languages = std::move(tags);
#endif

        return c;
    }
}
