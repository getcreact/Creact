#include <doctest/doctest.h>

#include "core/ascii.h"
#include "render/backend/text/generic_family.h"
#include "render/backend/text/system_font_tables.h"
#include "render/backend/text/system_fonts.h"

#include <algorithm>
#include <cstdint>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace creact::test {
    namespace {
        bool hasDuplicates(const std::vector<std::string> &names) {
            return std::set<std::string>(names.begin(), names.end()).size() != names.size();
        }

        bool contains(const std::vector<std::string> &names, std::string_view name) {
            return std::ranges::find(names, name) != names.end();
        }
    }

    TEST_SUITE_BEGIN("system-fonts");

    TEST_CASE("system fonts: CSS generic keywords map to their generic family") {
        CHECK(genericFamilyOf("system-ui") == GenericFamily::SystemUi);
        CHECK(genericFamilyOf("-apple-system") == GenericFamily::SystemUi);
        CHECK(genericFamilyOf("blinkmacsystemfont") == GenericFamily::SystemUi);
        CHECK(genericFamilyOf("sans-serif") == GenericFamily::SansSerif);
        CHECK(genericFamilyOf("ui-sans-serif") == GenericFamily::SansSerif);
        CHECK(genericFamilyOf("serif") == GenericFamily::Serif);
        CHECK(genericFamilyOf("ui-serif") == GenericFamily::Serif);
        CHECK(genericFamilyOf("monospace") == GenericFamily::Monospace);
        CHECK(genericFamilyOf("ui-monospace") == GenericFamily::Monospace);
        CHECK(genericFamilyOf("cursive") == GenericFamily::Cursive);
        CHECK(genericFamilyOf("fantasy") == GenericFamily::Fantasy);
        CHECK(genericFamilyOf("emoji") == GenericFamily::Emoji);
        CHECK(genericFamilyOf("math") == GenericFamily::Math);
        CHECK(genericFamilyOf("fangsong") == GenericFamily::Fangsong);
        CHECK(genericFamilyOf("ui-rounded") == GenericFamily::Rounded);
    }

    TEST_CASE("system fonts: real family names and unlowered keywords are not generic") {
        CHECK(genericFamilyOf("arial") == GenericFamily::None);
        CHECK(genericFamilyOf("") == GenericFamily::None);
        CHECK(genericFamilyOf("Serif") == GenericFamily::None);
        CHECK(genericFamilyOf(" serif") == GenericFamily::None);
    }

    TEST_CASE("system fonts: every generic family has distinct candidates, none for None") {
        CHECK(genericFamilyCandidates(GenericFamily::None, {}).empty());
        for (const GenericFamily generic:
             {GenericFamily::SystemUi, GenericFamily::SansSerif, GenericFamily::Serif, GenericFamily::Monospace,
              GenericFamily::Cursive, GenericFamily::Fantasy, GenericFamily::Emoji, GenericFamily::Math,
              GenericFamily::Fangsong, GenericFamily::Rounded}) {
            const std::vector<std::string> candidates = genericFamilyCandidates(generic, {});
            CHECK_FALSE(candidates.empty());
            CHECK_FALSE(hasDuplicates(candidates));
        }
    }

    TEST_CASE("system fonts: non-sans generics end with the sans candidates as a safety net") {
        const std::vector<std::string> sans = genericFamilyCandidates(GenericFamily::SansSerif, {});
        const std::vector<std::string> mono = genericFamilyCandidates(GenericFamily::Monospace, {});
        REQUIRE_FALSE(sans.empty());
        for (const std::string &name: sans) CHECK(contains(mono, name));
    }

    TEST_CASE("system fonts: the host's family and file come first for its generic") {
        SystemFontFamilies host;
        host.serif = "Host Serif";
        host.serifFile = "/fonts/host-serif.ttf";
        host.emoji = "Host Emoji";

        const std::vector<std::string> serif = genericFamilyCandidates(GenericFamily::Serif, host);
        REQUIRE(serif.size() >= 2);
        CHECK(serif[0] == "Host Serif");
        CHECK(serif[1] == "/fonts/host-serif.ttf");
        CHECK(genericFamilyCandidates(GenericFamily::Emoji, host).front() == "Host Emoji");
    }

    TEST_CASE("system fonts: system-ui follows the host's sans, ui-rounded keeps its rounded default first") {
        const std::vector<std::string> roundedDefault = genericFamilyCandidates(GenericFamily::Rounded, {});
        REQUIRE_FALSE(roundedDefault.empty());

        SystemFontFamilies host;
        host.sans = "Host Sans";

        CHECK(genericFamilyCandidates(GenericFamily::SystemUi, host).front() == "Host Sans");
        const std::vector<std::string> rounded = genericFamilyCandidates(GenericFamily::Rounded, host);
        CHECK(rounded.front() == roundedDefault.front());
        CHECK(contains(rounded, "Host Sans"));
    }

    TEST_CASE("system fonts: every well-known family is lower case and has candidate files") {
        const std::vector<std::string_view> families = wellKnownFontFamilies();
        REQUIRE_FALSE(families.empty());
        for (const std::string_view family: families) {
            const std::string name(family);
            CAPTURE(name);
            CHECK(std::ranges::none_of(family, isAsciiUpper));
            CHECK_FALSE(wellKnownFontFiles(family).empty());
        }

        CHECK(wellKnownFontFiles("no such family").empty());
    }

#if defined(_WIN32)
    TEST_CASE("system fonts: Segoe UI files live under the Windows fonts directory") {
        const std::vector<std::string> files = wellKnownFontFiles("segoe ui");
        REQUIRE_FALSE(files.empty());
        CHECK(files.front().ends_with("/Fonts/segoeui.ttf"));
        CHECK(files.front().find('\\') == std::string::npos);
        CHECK(wellKnownFontFiles("Segoe UI").empty());
    }
#endif

    TEST_CASE("system fonts: the glyph fallback chain includes the platform emoji font") {
        const std::string emoji = genericFamilyCandidates(GenericFamily::Emoji, {}).front();

        const auto chain = systemFallbackFamilies();
        CHECK(std::ranges::any_of(chain, [&](const char *family) { return emoji == family; }));
    }

    TEST_CASE("system fonts: font directories and last resort font paths are listed") {
        CHECK_FALSE(systemFontDirectories().empty());
        CHECK_FALSE(systemFallbackFontPaths().empty());
    }

    TEST_SUITE_END();
}
